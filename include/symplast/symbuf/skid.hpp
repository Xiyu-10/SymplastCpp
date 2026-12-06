// skid.h
#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>
#include <stdexcept>
#include <thread>

/**
 * SKID (Source Known Identifier) - a 64-bit time-ordered unique ID generator.
 *
 * Bit layout (64-bit signed integer):
 *   [63]     sign / epoch half   (1 = negative half, 0 = positive half)
 *   [62..31] timestamp tick      (32 bits, 250ms per tick)
 *   [30..24] application ID      (7 bits, max 127)
 *   [23..18] app instance ID     (6 bits, max 63)
 *   [17..0]  sequence            (18 bits, max 262143)
 */
class SKIDGenerator {
public:
  // ===== Bit allocation =====
  static constexpr int kSequenceBits = 18;
  static constexpr int kInstanceBits = 6;
  static constexpr int kAppBits = 7;
  static constexpr int kTimestampBits = 32;

  static constexpr int64_t kMaxSequence = (1LL << kSequenceBits) - 1; // 262143
  static constexpr int64_t kMaxInstanceId = (1LL << kInstanceBits) - 1; // 63
  static constexpr int64_t kMaxAppId = (1LL << kAppBits) - 1;           // 127

  static constexpr int kInstanceShift = kSequenceBits;            // 18
  static constexpr int kAppShift = kSequenceBits + kInstanceBits; // 24
  static constexpr int kTimestampShift =
      kSequenceBits + kInstanceBits + kAppBits; // 31
  static constexpr int kSignShift = 63;

  // Timestamp resolution: one tick every 250ms.
  static constexpr int64_t kTickMs = 250;

  // Default epoch: 2020-01-01T00:00:00Z (UTC), in milliseconds.
  static constexpr int64_t kDefaultEpochMs = 1577836800000LL;

  // Clock-drift freeze threshold: drifts within this window are absorbed
  // by freezing the tick; larger drifts are treated as fatal.
  static constexpr int64_t kDefaultFreezeMs = 5000;

  /**
   * @param appId              Application ID, range [0, 127].
   * @param instanceId         App instance ID, range [0, 63].
   * @param epochMs            Custom epoch in milliseconds.
   * @param freezeThresholdMs  Max tolerable backward clock drift in ms.
   */
  explicit SKIDGenerator(uint8_t appId, uint8_t instanceId,
                         int64_t epochMs = kDefaultEpochMs,
                         int64_t freezeThresholdMs = kDefaultFreezeMs)
      : appId_(appId), instanceId_(instanceId), epochMs_(epochMs),
        freezeThresholdMs_(freezeThresholdMs) {
    if (appId > kMaxAppId)
      throw std::invalid_argument("appId out of range [0, 127]");
    if (instanceId > kMaxInstanceId)
      throw std::invalid_argument("instanceId out of range [0, 63]");

    // Pre-fetch the current tick so the first call to nextId() stays
    // on the fast path (no syscall).
    cachedTick_.store(currentTick(), std::memory_order_relaxed);
  }

  // Non-copyable: internal atomics must not be duplicated.
  SKIDGenerator(const SKIDGenerator &) = delete;
  SKIDGenerator &operator=(const SKIDGenerator &) = delete;

  /**
   * Generate the next SKID.
   *
   * Fast path: one relaxed atomic load + one relaxed atomic fetch_add +
   * a few bit shifts. No mutex, no syscall, no random number generation.
   *
   * Thread-safe.
   */
  int64_t nextId() {
    // 1) Fast path: read the cached tick and advance the sequence.
    int64_t tick = cachedTick_.load(std::memory_order_relaxed);
    int64_t seq = sequence_.fetch_add(1, std::memory_order_relaxed);

    // 2) Sequence exhausted within the current tick -> wait for next tick.
    //    Triggered when the low 18 bits of seq wrap to zero (and it is not
    //    the very first ID). This is the intentional back-pressure of SKID:
    //    generation rate is capped at 262144 IDs per 250ms per instance.
    if (seq > 0 && (seq & kMaxSequence) == 0) {
      tick = waitNextTick(tick);
      cachedTick_.store(tick, std::memory_order_relaxed);
    }

    // 3) NOTE: Clock-drift handling belongs to the background thread that
    //    periodically refreshes cachedTick_. If the wall clock lags behind
    //    cachedTick_ by <= freezeThresholdMs_, do NOT update the cache and
    //    keep consuming the frozen tick. If the drift exceeds the threshold,
    //    raise an error (or let the supervisor restart the process with a
    //    new instanceId).

    return pack(tick, seq & kMaxSequence);
  }

  // ===== Decoding =====
  struct IdParts {
    bool firstHalf;      // true = negative half (pre-epoch ~34 years).
    int64_t tick;        // Raw 250ms tick value.
    int64_t timestampMs; // Absolute epoch-based timestamp in ms.
    uint8_t appId;
    uint8_t instanceId;
    int64_t sequence;
  };

  IdParts parse(int64_t id) const {
    IdParts p;
    p.firstHalf = (id < 0); // Sign bit = 1 -> negative half.
    p.tick = (id >> kTimestampShift) & ((1LL << kTimestampBits) - 1);
    p.timestampMs = p.tick * kTickMs + epochMs_;
    p.appId = static_cast<uint8_t>((id >> kAppShift) & kMaxAppId);
    p.instanceId =
        static_cast<uint8_t>((id >> kInstanceShift) & kMaxInstanceId);
    p.sequence = id & kMaxSequence;
    return p;
  }

  uint8_t appId() const noexcept { return appId_; }
  uint8_t instanceId() const noexcept { return instanceId_; }

private:
  // Pack tick, appId, instanceId and sequence into a signed 64-bit integer.
  int64_t pack(int64_t tick, int64_t seq) const {
    // Two halves cover ~68 years in total:
    //   - Negative half: elapsed ticks < 2^32 (sign bit = 1).
    //   - Positive half: elapsed ticks >= 2^32 (sign bit = 0).
    // Both halves remain monotonic under signed int64 ordering.
    int64_t signBit = 0;
    uint32_t timestamp32;
    if (tick < (1LL << kTimestampBits)) {
      signBit = 1LL << kSignShift;
      timestamp32 = static_cast<uint32_t>(tick);
    } else {
      signBit = 0;
      timestamp32 = static_cast<uint32_t>(tick & ((1LL << kTimestampBits) - 1));
    }

    return signBit | (static_cast<int64_t>(timestamp32) << kTimestampShift) |
           (static_cast<int64_t>(appId_) << kAppShift) |
           (static_cast<int64_t>(instanceId_) << kInstanceShift) | seq;
  }

  static int64_t nowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::system_clock::now().time_since_epoch())
        .count();
  }

  int64_t currentTick() const { return (nowMs() - epochMs_) / kTickMs; }

  // Spin until the wall clock reaches the next tick boundary.
  int64_t waitNextTick(int64_t currentTick) const {
    const int64_t nextTick = currentTick + 1;
    while (this->currentTick() < nextTick) {
      std::this_thread::yield(); // Usually waits well under 250ms.
    }
    return nextTick;
  }

  uint8_t appId_;
  uint8_t instanceId_;
  int64_t epochMs_;
  int64_t freezeThresholdMs_;

  std::atomic<int64_t> cachedTick_{0};
  std::atomic<int64_t> sequence_{0};
};