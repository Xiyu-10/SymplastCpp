#include <optional>
#include <symplast/application.hpp>
#include <symplast/utils.hpp>

#include <cstdio>

#include <windows.h>
#include <winuser.h>
#include <wrl.h>

#include <combaseapi.h>

#include <WebView2.h>

#include <wil/stl.h>

using namespace Microsoft::WRL;

symplast::Application *instance = nullptr;
std::optional<int> exitCode = std::nullopt;

struct symplast::ApplicationPlatformData {
  WNDCLASSEXW windowClass = {};
  HWND hWnd = NULL;
  std::wstring className;
  ICoreWebView2Controller *controller = nullptr;
  ICoreWebView2 *webView = nullptr;
  std::wstring appName;
  EventRegistrationToken webviewWebMessageReceivedERT;
  HINSTANCE hInstance;
  int nCmdShow;
};

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
  switch (msg) {
  case WM_SIZE: {
    auto platformData = symplast::Application::getInstance()->getPlatformData();
    if (platformData->controller) {
      RECT bounds;
      GetClientRect(hWnd, &bounds);
      platformData->controller->put_Bounds(bounds);
    }
    break;
  }
  case WM_DESTROY:
    symplast::Application::getInstance()->beforeQuit.emit();
    PostQuitMessage(0);
    break;
  default:
    return DefWindowProcW(hWnd, msg, wParam, lParam);
  }
  return 0;
}

symplast::Application::Application(symplast::ApplicationOptions options) {
  if (instance != nullptr) {
    throw std::runtime_error(
        "'symplast::Application' should be only initialized once. If you want "
        "to "
        "get the instance, use 'symplast::Application::getInstance' instead.");
  }
  instance = this;
  this->options = options;
  platformData = std::make_shared<ApplicationPlatformData>();

  platformData->hInstance = GetModuleHandleW(NULL);

  STARTUPINFO si = {sizeof(si)};
  GetStartupInfo(&si);
  platformData->nCmdShow =
      (si.dwFlags & STARTF_USESHOWWINDOW) ? si.wShowWindow : SW_SHOWDEFAULT;

  if (options.win32_redirectStdio) {
    if (AttachConsole(ATTACH_PARENT_PROCESS)) {
      FILE *fp;
      freopen_s(&fp, "CONOUT$", "w", stdout);
      freopen_s(&fp, "CONOUT$", "w", stderr);
    }
  }

  WNDCLASSEXW &wc = platformData->windowClass;
  wc.cbSize = sizeof(WNDCLASSEX);
  wc.style = CS_HREDRAW | CS_VREDRAW;
  wc.lpfnWndProc = WndProc;
  wc.hInstance = platformData->hInstance;
  wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
  wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
  platformData->className = utils::utf8ToWide(options.name);
  platformData->appName = utils::utf8ToWide(options.name);
  wc.lpszClassName = platformData->className.c_str();
  RegisterClassExW(&platformData->windowClass);
};

int symplast::Application::exec() {
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  auto flags = WS_OVERLAPPEDWINDOW;
  if (options.desktopOptions.frameless)
    flags &= ~WS_THICKFRAME;
  HWND hWnd = CreateWindowExW(
      0, platformData->className.c_str(), platformData->appName.c_str(),
      WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1024, 768, nullptr,
      nullptr, platformData->hInstance, nullptr);
  if (!hWnd)
    return 1;
  ShowWindow(hWnd, platformData->nCmdShow);
  UpdateWindow(hWnd);

  CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

  CreateCoreWebView2EnvironmentWithOptions(
      nullptr, nullptr, nullptr,
      Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
          [hWnd, this](HRESULT envResult,
                       ICoreWebView2Environment *env) -> HRESULT {
            if (FAILED(envResult) || !env)
              return envResult;
            env->CreateCoreWebView2Controller(
                hWnd,
                Callback<
                    ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                    [hWnd,
                     this](HRESULT ctrlResult,
                           ICoreWebView2Controller *controller) -> HRESULT {
                      if (FAILED(ctrlResult) || !controller)
                        return ctrlResult;

                      platformData->controller = controller;
                      platformData->controller->AddRef();
                      platformData->controller->get_CoreWebView2(
                          &platformData->webView);

                      auto webview = platformData->webView;

                      webview->add_WebMessageReceived(
                          Microsoft::WRL::Callback<
                              ICoreWebView2WebMessageReceivedEventHandler>(
                              [&](ICoreWebView2 *sender,
                                  ICoreWebView2WebMessageReceivedEventArgs
                                      *args) -> HRESULT {
                                wil::unique_cotaskmem_string s;
                                args->TryGetWebMessageAsString(&s);
                                if (s.is_valid()) {
                                } else
                                  return S_OK;

                                return S_OK;
                              })
                              .Get(),
                          &platformData->webviewWebMessageReceivedERT);

                      RECT rc;
                      GetClientRect(hWnd, &rc);
                      platformData->controller->put_Bounds(rc);

                      ready.emit();

                      return S_OK;
                    })
                    .Get());
            return S_OK;
          })
          .Get());

  MSG msg;
  while (GetMessage(&msg, nullptr, 0, 0)) {
    if (exitCode.has_value())
      break;
    TranslateMessage(&msg);
    DispatchMessage(&msg);
  }

  quit.emit();

  CoUninitialize();

  return exitCode.value_or((int)msg.wParam);
}

symplast::Application::~Application() {}

std::shared_ptr<symplast::ApplicationPlatformData>
symplast::Application::getPlatformData() {
  return platformData;
}

void symplast::Application::navigate(std::string url) {
  platformData->webView->Navigate(utils::utf8ToWide(url).c_str());
}

symplast::Application *symplast::Application::getInstance() { return instance; }

void symplast::Application::exit(int code) { exitCode = code; }