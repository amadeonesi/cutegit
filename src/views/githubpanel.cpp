// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#include "views/githubpanel.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <utility>

#include "base/event_loop.h"
#include "base/i18n.h"
#include "base/process.h"
#include "ui/application.h"
#include "ui/color_mixer.h"
#include "ui/color_provider.h"
#include "ui/label.h"
#include "ui/painter.h"
#include "ui/progress_bar.h"
#include "ui/round_image_button.h"
#include "ui/theme.h"
#include "ui/view.h"
#include "ui/window.h"
#include "widgets/colors.h"
#include "widgets/metrics.h"

#ifdef CUTEGIT_HAVE_WEBKIT
#include <cstddef>

#include <WebKit/WKBase.h>
#include <WebKit/WKErrorRef.h>
#include <WebKit/WKEvent.h>
#include <WebKit/WKEventCutefish.h>
#include <WebKit/WKMainRunLoop.h>
#include <WebKit/WKPage.h>
#include <WebKit/WKPageConfigurationRef.h>
#include <WebKit/WKPageNavigationClient.h>
#include <WebKit/WKPreferencesRef.h>
#include <WebKit/WKPreferencesRefPrivate.h>
#include <WebKit/WKString.h>
#include <WebKit/WKType.h>
#include <WebKit/WKURL.h>
#include <WebKit/WKView.h>
#include <WebKit/WKViewClient.h>

#include <sys/epoll.h>
#include <unistd.h>
#include <unordered_map>
#include <vector>

#include "ui/bitmap.h"
#include "ui/canvas_2d.h"
#endif

using namespace cutefish::ui;
using cutefish::i18n::tr;

namespace cutegit {

namespace {

constexpr double kHeaderHeight = 54;

#ifdef CUTEGIT_HAVE_WEBKIT
std::string fromWKString(WKStringRef string)
{
    if (!string)
        return {};
    const size_t capacity = WKStringGetMaximumUTF8CStringSize(string);
    if (capacity == 0)
        return {};
    std::vector<char> buffer(capacity);
    WKStringGetUTF8CString(string, buffer.data(), buffer.size());
    return std::string(buffer.data());
}

std::string currentUrlString(WKPageRef page)
{
    WKURLRef url = WKPageCopyActiveURL(page);
    if (!url)
        return {};
    WKStringRef string = WKURLCopyString(url);
    std::string result = fromWKString(string);
    WKRelease(string);
    WKRelease(url);
    return result;
}

WKEventModifiers wkModifiers(uint32_t modifiers)
{
    WKEventModifiers result = 0;
    if (modifiers & ShiftModifier)
        result |= kWKEventModifiersShiftKey;
    if (modifiers & ControlModifier)
        result |= kWKEventModifiersControlKey;
    if (modifiers & AltModifier)
        result |= kWKEventModifiersAltKey;
    if (modifiers & SuperModifier)
        result |= kWKEventModifiersMetaKey;
    return result;
}

WKEventMouseButton wkMouseButton(MouseButton button)
{
    switch (button) {
    case MouseButton::Left:
        return kWKEventMouseButtonLeftButton;
    case MouseButton::Right:
        return kWKEventMouseButtonRightButton;
    case MouseButton::Middle:
        return kWKEventMouseButtonMiddleButton;
    case MouseButton::Back:
        return kWKEventMouseButtonBackButton;
    case MouseButton::Forward:
        return kWKEventMouseButtonForwardButton;
    }
    return kWKEventMouseButtonNoButton;
}

WKEventMouseButtons wkMouseButtons(MouseButton button)
{
    switch (button) {
    case MouseButton::Left:
        return kWKEventMouseButtonsLeft;
    case MouseButton::Right:
        return kWKEventMouseButtonsRight;
    case MouseButton::Middle:
        return kWKEventMouseButtonsMiddle;
    case MouseButton::Back:
        return kWKEventMouseButtonsBack;
    case MouseButton::Forward:
        return kWKEventMouseButtonsForward;
    }
    return 0;
}

CursorShape cursorForName(const char* name)
{
    if (!name)
        return CursorShape::Default;
    const std::string cursor(name);
    if (cursor == "pointer" || cursor == "hand")
        return CursorShape::Pointer;
    if (cursor == "text" || cursor == "vertical-text")
        return CursorShape::Text;
    if (cursor == "grab")
        return CursorShape::Grab;
    if (cursor == "grabbing")
        return CursorShape::Grabbing;
    if (cursor == "not-allowed" || cursor == "no-drop")
        return CursorShape::NotAllowed;
    if (cursor == "ew-resize" || cursor == "col-resize")
        return CursorShape::ResizeHorizontal;
    if (cursor == "ns-resize" || cursor == "row-resize")
        return CursorShape::ResizeVertical;
    if (cursor == "help")
        return CursorShape::Help;
    if (cursor == "wait")
        return CursorShape::Wait;
    if (cursor == "progress")
        return CursorShape::Progress;
    if (cursor == "crosshair")
        return CursorShape::Crosshair;
    if (cursor == "copy")
        return CursorShape::Copy;
    if (cursor == "context-menu")
        return CursorShape::ContextMenu;
    if (cursor == "move" || cursor == "all-scroll")
        return CursorShape::Move;
    if (cursor == "e-resize")
        return CursorShape::ResizeEast;
    if (cursor == "w-resize")
        return CursorShape::ResizeWest;
    if (cursor == "n-resize")
        return CursorShape::ResizeNorth;
    if (cursor == "s-resize")
        return CursorShape::ResizeSouth;
    if (cursor == "ne-resize")
        return CursorShape::ResizeNorthEast;
    if (cursor == "nw-resize")
        return CursorShape::ResizeNorthWest;
    if (cursor == "se-resize")
        return CursorShape::ResizeSouthEast;
    if (cursor == "sw-resize")
        return CursorShape::ResizeSouthWest;
    return CursorShape::Default;
}
#endif

} // namespace

#ifdef CUTEGIT_HAVE_WEBKIT
class WebPageView : public View
{
public:
    WebPageView();
    ~WebPageView() override;

    void load(std::string url);
    void goBack();
    void goForward();
    void reload();
    bool canGoBack() const;
    bool canGoForward() const;
    const std::string& currentUrl() const { return m_currentUrl; }
    void setPageVisible(bool visible);

    std::function<void(std::string title, std::string url, std::string error)> onNavigationChanged;

    bool acceptsPointer() const override { return true; }
    bool acceptsFocus() const override { return true; }
    CursorShape cursorShape() const override { return m_cursor; }

protected:
    void layout() override;
    void paint(Painter& painter) override;
    void focusIn(FocusReason reason) override;
    void focusOut() override;
    void pointerPress(const PointerEvent& event) override;
    void pointerMove(const PointerEvent& event) override;
    void pointerRelease(const PointerEvent& event) override;
    void hoverMove(const PointerEvent& event) override;
    bool scroll(const ScrollEvent& event) override;
    bool keyPress(const KeyEvent& event) override;
    bool keyRelease(const KeyEvent& event) override;

private:
    struct Buffer
    {
        const void* data = nullptr;
        int width = 0;
        int height = 0;
        size_t stride = 0;
    };

    void startWebKitLoop();
    void iterateWebKit();
    void scheduleWebKit();
    void copyFrame(uint64_t id);
    void notifyNavigation(std::string title, std::string url, std::string error);
    void sendMouse(const PointerEvent& event, WKEventType type);
    void sendKeyboard(const KeyEvent& event, WKEventType type);
    void updateActivity();

    static void bufferCreated(WKViewRef view, const WKViewBuffer* buffer, const void* info);
    static void bufferDestroyed(WKViewRef view, uint64_t id, const void* info);
    static void frameRendered(WKViewRef view, uint64_t id, const WKRect* damage, size_t damageCount, int fence,
                              const void* info);
    static void cursorChanged(WKViewRef view, const char* name, const void* info);
    static void toolTipChanged(WKViewRef view, const char* toolTip, const void* info);
    static void navigationStarted(WKPageRef page, WKNavigationRef navigation, WKTypeRef userData, const void* info);
    static void navigationCommitted(WKPageRef page, WKNavigationRef navigation, WKTypeRef userData,
                                   const void* info);
    static void navigationFinished(WKPageRef page, WKNavigationRef navigation, WKTypeRef userData,
                                   const void* info);
    static void navigationFailed(WKPageRef page, WKNavigationRef navigation, WKErrorRef error, WKTypeRef userData,
                                 const void* info);
    static void navigationProvisionalFailed(WKPageRef page, WKNavigationRef navigation, WKErrorRef error,
                                            WKTypeRef userData, const void* info);
    static void processCrashed(WKPageRef page, const void* info);

    WKViewRef m_view = nullptr;
    WKPageRef m_page = nullptr;
    WKPageNavigationClientV0 m_navigationClient{};
    WKViewClientV1 m_viewClient{};
    std::unordered_map<uint64_t, Buffer> m_buffers;
    cutefish::ui::Bitmap m_frame;
    bool m_hasFrame = false;
    bool m_pageVisible = false;
    bool m_loading = true;
    std::string m_currentUrl;
    CursorShape m_cursor = CursorShape::Default;
    int m_mouseButtons = 0;
    cutefish::base::EventLoop* m_loop = nullptr;
    int m_watch = 0;
    int m_timer = 0;
    bool m_destroyed = false;
    double m_lastScale = 1;
    SizeF m_lastSize;
    BusyIndicator* m_spinner;
    Label* m_message;
};
#else
class WebPageView : public View
{
public:
    WebPageView()
    {
        setLayoutHints({.fillWidth = true, .fillHeight = true});
        m_message = addChild<Label>(tr("The embedded GitHub panel needs the cutefish-webkit package. "
                                       "Use the browser button to open github.com instead."));
        m_message->setFontSize(metrics::footnote);
        m_message->setColor(ColorId::DisabledText);
        m_message->setTextAlignment(Label::TextAlignment::Center);
        m_message->setWrap(true);
    }

    void load(std::string url) { m_url = std::move(url); }
    void goBack() {}
    void goForward() {}
    void reload() {}
    bool canGoBack() const { return false; }
    bool canGoForward() const { return false; }
    const std::string& currentUrl() const { return m_url; }
    void setPageVisible(bool) {}
    std::function<void(std::string, std::string, std::string)> onNavigationChanged;
    std::string m_url;

protected:
    void layout() override
    {
        const double width = std::max(0.0, geometry().width - 64);
        m_message->setGeometry({32, 32, width, std::max(0.0, geometry().height - 64)});
    }

private:
    Label* m_message;
};
#endif

#ifdef CUTEGIT_HAVE_WEBKIT
WebPageView::WebPageView()
{
    setTracksHover(true);
    setLayoutHints({.fillWidth = true, .fillHeight = true});

    WKPageConfigurationRef configuration = WKPageConfigurationCreate();
    WKPreferencesRef preferences = WKPageConfigurationGetPreferences(configuration);
    // Shared memory keeps the page a plain CPU bitmap that the toolkit can
    // draw without another EGL context. The page is a small side panel, so
    // the cost is bounded.
    WKStringRef hardwarePreference = WKStringCreateWithUTF8CString("HardwareAccelerationEnabled");
    WKPreferencesSetBoolValueForKeyForTesting(preferences, false, hardwarePreference);
    WKRelease(hardwarePreference);
    m_view = WKViewCreate(configuration, WKSizeMake(320, 600));
    WKRelease(configuration);

    m_page = WKViewGetPage(m_view);
    WKViewSetDeviceScaleFactor(m_view, 1);
    WKViewSetVisible(m_view, false);
    WKViewSetInWindow(m_view, false);
    WKViewSetActive(m_view, false);
    WKViewSetFocused(m_view, false);

    m_viewClient.base.clientInfo = this;
    m_viewClient.bufferCreated = &WebPageView::bufferCreated;
    m_viewClient.bufferDestroyed = &WebPageView::bufferDestroyed;
    m_viewClient.frame = &WebPageView::frameRendered;
    m_viewClient.setCursor = &WebPageView::cursorChanged;
    m_viewClient.toolTipChanged = &WebPageView::toolTipChanged;
    m_viewClient.base.version = 1;
    WKViewSetViewClient(m_view, &m_viewClient.base);

    m_navigationClient.base.clientInfo = this;
    m_navigationClient.base.version = 0;
    m_navigationClient.didStartProvisionalNavigation = &WebPageView::navigationStarted;
    m_navigationClient.didCommitNavigation = &WebPageView::navigationCommitted;
    m_navigationClient.didFinishNavigation = &WebPageView::navigationFinished;
    m_navigationClient.didFailNavigation = &WebPageView::navigationFailed;
    m_navigationClient.didFailProvisionalNavigation = &WebPageView::navigationProvisionalFailed;
    m_navigationClient.webProcessDidCrash = &WebPageView::processCrashed;
    WKPageSetPageNavigationClient(m_page, &m_navigationClient.base);

    m_spinner = addChild<BusyIndicator>();
    m_spinner->setRunning(true);
    m_message = addChild<Label>(tr("Loading GitHub..."));
    m_message->setFontSize(metrics::footnote);
    m_message->setColor(ColorId::DisabledText);
    m_message->setTextAlignment(Label::TextAlignment::Center);
    m_message->setWrap(true);

    m_loop = &Application::instance()->loop();
    startWebKitLoop();
    load("https://github.com");
}

WebPageView::~WebPageView()
{
    m_destroyed = true;
    if (m_watch)
        m_loop->unwatch(m_watch);
    if (m_timer)
        m_loop->stopTimer(m_timer);
    m_buffers.clear();
    if (m_view) {
        WKRelease(m_view);
        m_view = nullptr;
        m_page = nullptr;
    }
}

void WebPageView::startWebKitLoop()
{
    const int descriptor = WKMainRunLoopGetDescriptor();
    if (descriptor < 0 || !m_loop)
        return;
    m_watch = m_loop->watch(descriptor, EPOLLIN, [this](uint32_t) { iterateWebKit(); });
    iterateWebKit();
}

void WebPageView::iterateWebKit()
{
    if (m_destroyed)
        return;
    const double seconds = WKMainRunLoopIterate();
    if (m_timer) {
        m_loop->stopTimer(m_timer);
        m_timer = 0;
    }
    if (seconds >= 0) {
        const auto delay = std::chrono::milliseconds(std::clamp(int(std::ceil(seconds * 1000)), 1, 500));
        m_timer = m_loop->startTimer(delay, false, [this] {
            m_timer = 0;
            iterateWebKit();
        });
    }
}

void WebPageView::load(std::string url)
{
    if (!m_view || !m_page || url.empty())
        return;
    m_currentUrl = std::move(url);
    m_loading = true;
    if (m_spinner)
        m_spinner->setVisible(true);
    if (m_message) {
        m_message->setText(tr("Loading GitHub..."));
        m_message->setColor(ColorId::DisabledText);
        m_message->setVisible(true);
    }
    WKURLRef wkUrl = WKURLCreateWithUTF8CString(m_currentUrl.c_str());
    WKPageLoadURL(m_page, wkUrl);
    WKRelease(wkUrl);
    requestLayout();
    requestPaint();
}

void WebPageView::goBack()
{
    if (m_page && WKPageCanGoBack(m_page))
        WKPageGoBack(m_page);
}

void WebPageView::goForward()
{
    if (m_page && WKPageCanGoForward(m_page))
        WKPageGoForward(m_page);
}

void WebPageView::reload()
{
    if (m_page)
        WKPageReload(m_page);
}

bool WebPageView::canGoBack() const
{
    return m_page && WKPageCanGoBack(m_page);
}

bool WebPageView::canGoForward() const
{
    return m_page && WKPageCanGoForward(m_page);
}

void WebPageView::setPageVisible(bool visible)
{
    m_pageVisible = visible;
    updateActivity();
}

void WebPageView::updateActivity()
{
    if (!m_view)
        return;
    const Window* window = this->window();
    WKViewSetVisible(m_view, m_pageVisible);
    WKViewSetInWindow(m_view, m_pageVisible);
    WKViewSetActive(m_view, m_pageVisible && window && window->isActive());
    WKViewSetFocused(m_view, m_pageVisible && hasFocus());
    WKViewSetDarkAppearance(m_view, Theme::current().darkMode);
}

void WebPageView::notifyNavigation(std::string title, std::string url, std::string error)
{
    if (onNavigationChanged)
        onNavigationChanged(std::move(title), std::move(url), std::move(error));
}

void WebPageView::layout()
{
    if (m_view) {
        const SizeF size = geometry().size();
        if (!(size == m_lastSize)) {
            m_lastSize = size;
            WKViewSetSize(m_view, WKSizeMake(std::max(1.0, size.width), std::max(1.0, size.height)));
        }
        const double scale = window() ? window()->scale() : 1;
        if (scale != m_lastScale) {
            m_lastScale = scale;
            WKViewSetDeviceScaleFactor(m_view, scale);
        }
        updateActivity();
    }

    const double centerY = geometry().height / 2;
    if (m_spinner)
        m_spinner->setGeometry({std::round((geometry().width - 22) / 2), std::round(centerY - 42), 22, 22});
    if (m_message)
        m_message->setGeometry({32, std::round(centerY - 8), std::max(0.0, geometry().width - 64), 44});
}

void WebPageView::paint(Painter& painter)
{
    painter.fillRect(localRect(), Color::rgb(0xFFFFFF));
    if (m_frame.isNull())
        return;
    Canvas2D canvas(painter);
    canvas.setImageSmoothing(Canvas2D::Smoothing::High);
    canvas.drawBitmap(m_frame, localRect());
}

void WebPageView::focusIn(FocusReason)
{
    if (m_view)
        WKViewSetFocused(m_view, true);
    requestPaint();
}

void WebPageView::focusOut()
{
    if (m_view)
        WKViewSetFocused(m_view, false);
}

void WebPageView::sendMouse(const PointerEvent& event, WKEventType type)
{
    if (!m_view)
        return;
    WKMouseEvent wkEvent{};
    wkEvent.type = type;
    wkEvent.button = type == kWKEventMouseMove ? kWKEventMouseButtonNoButton : wkMouseButton(event.button);
    wkEvent.buttons = WKEventMouseButtons(m_mouseButtons);
    const PointF global = mapToWindow(event.position);
    wkEvent.position = WKPointMake(event.position.x, event.position.y);
    wkEvent.globalPosition = WKPointMake(global.x, global.y);
    wkEvent.clickCount = event.clickCount;
    wkEvent.modifiers = wkModifiers(event.modifiers);
    wkEvent.timestamp = 0;
    WKViewSendMouseEvent(m_view, &wkEvent);
}

void WebPageView::pointerPress(const PointerEvent& event)
{
    setFocus(FocusReason::Mouse);
    m_mouseButtons |= wkMouseButtons(event.button);
    sendMouse(event, kWKEventMouseDown);
}

void WebPageView::pointerMove(const PointerEvent& event)
{
    sendMouse(event, kWKEventMouseMove);
}

void WebPageView::pointerRelease(const PointerEvent& event)
{
    sendMouse(event, kWKEventMouseUp);
    m_mouseButtons &= ~wkMouseButtons(event.button);
}

void WebPageView::hoverMove(const PointerEvent& event)
{
    if (m_mouseButtons == 0)
        sendMouse(event, kWKEventMouseMove);
}

bool WebPageView::scroll(const ScrollEvent& event)
{
    if (!m_view)
        return false;
    WKWheelEvent wkEvent{};
    const PointF global = mapToWindow({geometry().width / 2, geometry().height / 2});
    wkEvent.position = WKPointMake(geometry().width / 2, geometry().height / 2);
    wkEvent.globalPosition = WKPointMake(global.x, global.y);
    wkEvent.delta = WKSizeMake(event.deltaX, event.deltaY);
    wkEvent.wheelTicks = WKSizeMake(event.value120X / 120.0, event.value120Y / 120.0);
    wkEvent.phase = event.precise && event.stop ? kWKWheelEventPhaseEnded : kWKWheelEventPhaseNone;
    wkEvent.momentumPhase = kWKWheelEventPhaseNone;
    wkEvent.hasPreciseDeltas = event.precise;
    wkEvent.modifiers = wkModifiers(event.modifiers);
    wkEvent.timestamp = 0;
    WKViewSendWheelEvent(m_view, &wkEvent);
    return true;
}

void WebPageView::sendKeyboard(const KeyEvent& event, WKEventType type)
{
    if (!m_view)
        return;
    WKKeyboardEvent wkEvent{};
    wkEvent.type = type;
    wkEvent.keysym = event.key;
    wkEvent.keycode = event.keycode ? event.keycode + 8 : 0;
    wkEvent.text = event.text.empty() ? nullptr : event.text.c_str();
    wkEvent.isAutoRepeat = event.repeat;
    wkEvent.isKeypad = false;
    wkEvent.modifiers = wkModifiers(event.modifiers);
    wkEvent.timestamp = 0;
    WKViewSendKeyboardEvent(m_view, &wkEvent);
}

bool WebPageView::keyPress(const KeyEvent& event)
{
    sendKeyboard(event, kWKEventKeyDown);
    return true;
}

bool WebPageView::keyRelease(const KeyEvent& event)
{
    sendKeyboard(event, kWKEventKeyUp);
    return true;
}

void WebPageView::bufferCreated(WKViewRef, const WKViewBuffer* buffer, const void* info)
{
    auto* self = static_cast<WebPageView*>(const_cast<void*>(info));
    Buffer stored;
    stored.data = buffer->data;
    stored.width = int(buffer->width);
    stored.height = int(buffer->height);
    stored.stride = buffer->strides[0];
    self->m_buffers[buffer->identifier] = stored;
    for (uint32_t i = 0; i < buffer->planeCount; ++i) {
        if (buffer->fds[i] >= 0)
            close(buffer->fds[i]);
    }
}

void WebPageView::bufferDestroyed(WKViewRef, uint64_t id, const void* info)
{
    auto* self = static_cast<WebPageView*>(const_cast<void*>(info));
    self->m_buffers.erase(id);
}

void WebPageView::frameRendered(WKViewRef view, uint64_t id, const WKRect*, size_t, int fence, const void* info)
{
    if (fence >= 0)
        close(fence);
    auto* self = static_cast<WebPageView*>(const_cast<void*>(info));
    auto found = self->m_buffers.find(id);
    if (found != self->m_buffers.end() && found->second.data && found->second.width > 0 && found->second.height > 0) {
        self->m_frame = Bitmap::copyOf(found->second.data, found->second.width, found->second.height,
                                       found->second.stride, Bitmap::Format::Argb32Premultiplied);
        self->m_hasFrame = true;
        self->m_loading = false;
        if (self->m_spinner)
            self->m_spinner->setVisible(false);
        if (self->m_message)
            self->m_message->setVisible(false);
        self->requestPaint();
    }
    WKViewFrameDisplayed(view);
}

void WebPageView::cursorChanged(WKViewRef, const char* name, const void* info)
{
    auto* self = static_cast<WebPageView*>(const_cast<void*>(info));
    self->m_cursor = cursorForName(name);
    self->setCursorShape(self->m_cursor);
}

void WebPageView::toolTipChanged(WKViewRef, const char* toolTip, const void* info)
{
    auto* self = static_cast<WebPageView*>(const_cast<void*>(info));
    self->setToolTip(toolTip ? toolTip : "");
}

void WebPageView::navigationStarted(WKPageRef page, WKNavigationRef, WKTypeRef, const void* info)
{
    auto* self = static_cast<WebPageView*>(const_cast<void*>(info));
    self->m_loading = true;
    if (self->m_spinner)
        self->m_spinner->setVisible(true);
    if (self->m_message) {
        self->m_message->setText(tr("Loading GitHub..."));
        self->m_message->setColor(ColorId::DisabledText);
        self->m_message->setVisible(true);
    }
    const std::string url = currentUrlString(page);
    self->notifyNavigation({}, url, {});
    self->requestPaint();
}

void WebPageView::navigationCommitted(WKPageRef page, WKNavigationRef, WKTypeRef, const void* info)
{
    auto* self = static_cast<WebPageView*>(const_cast<void*>(info));
    self->m_currentUrl = currentUrlString(page);
    self->notifyNavigation({}, self->m_currentUrl, {});
}

void WebPageView::navigationFinished(WKPageRef page, WKNavigationRef, WKTypeRef, const void* info)
{
    auto* self = static_cast<WebPageView*>(const_cast<void*>(info));
    WKStringRef titleRef = WKPageCopyTitle(page);
    std::string title = fromWKString(titleRef);
    if (titleRef)
        WKRelease(titleRef);
    self->m_currentUrl = currentUrlString(page);
    self->m_loading = false;
    self->notifyNavigation(std::move(title), self->m_currentUrl, {});
    if (self->m_message && !self->m_hasFrame)
        self->m_message->setVisible(true);
}

void WebPageView::navigationFailed(WKPageRef page, WKNavigationRef, WKErrorRef error, WKTypeRef, const void* info)
{
    auto* self = static_cast<WebPageView*>(const_cast<void*>(info));
    WKStringRef description = error ? WKErrorCopyLocalizedDescription(error) : nullptr;
    const std::string message = fromWKString(description);
    if (description)
        WKRelease(description);
    self->m_loading = false;
    if (self->m_spinner)
        self->m_spinner->setVisible(false);
    if (self->m_message) {
        self->m_message->setText(message.empty() ? tr("Could not load the page.") : message);
        self->m_message->setColor(ColorId::DestructiveAction);
        self->m_message->setVisible(true);
    }
    self->m_currentUrl = currentUrlString(page);
    self->notifyNavigation(tr("Could not load GitHub"), self->m_currentUrl,
                           message.empty() ? tr("Could not load the page.") : message);
}

void WebPageView::navigationProvisionalFailed(WKPageRef page, WKNavigationRef navigation, WKErrorRef error,
                                              WKTypeRef userData, const void* info)
{
    navigationFailed(page, navigation, error, userData, info);
}

void WebPageView::processCrashed(WKPageRef, const void* info)
{
    auto* self = static_cast<WebPageView*>(const_cast<void*>(info));
    if (self->m_spinner)
        self->m_spinner->setVisible(false);
    if (self->m_message) {
        self->m_message->setText(tr("The GitHub page stopped. Reopen the panel to try again."));
        self->m_message->setColor(ColorId::DestructiveAction);
        self->m_message->setVisible(true);
    }
    self->notifyNavigation(tr("GitHub stopped"), self->m_currentUrl,
                           tr("The GitHub page stopped. Reopen the panel to try again."));
}
#else
#endif

GitHubPanel::GitHubPanel()
{
    setFill(ColorRecipe(CuteColor::GlassPanel));
    setLayoutHints({.fillWidth = true, .fillHeight = true});
    setVisible(false);

    m_back = addChild<RoundImageButton>("chevron-left", 26);
    m_back->setButtonSize(26);
    m_back->setIconSize(14);
    m_back->setToolTip(tr("Back"));
    m_back->onClicked = [this] { goBack(); };
    m_forward = addChild<RoundImageButton>("chevron-right", 26);
    m_forward->setButtonSize(26);
    m_forward->setIconSize(14);
    m_forward->setToolTip(tr("Forward"));
    m_forward->onClicked = [this] { goForward(); };
    m_reload = addChild<RoundImageButton>("refresh", 26);
    m_reload->setButtonSize(26);
    m_reload->setIconSize(14);
    m_reload->setToolTip(tr("Reload"));
    m_reload->onClicked = [this] { reload(); };
    m_title = addChild<Label>(tr("GitHub.com"));
    m_title->setFontSize(12);
    m_title->setWeight(600);
    m_title->setElide(Label::Elide::Middle);
    m_url = addChild<Label>(m_urlText);
    m_url->setFontSize(10);
    m_url->setColor(ColorId::DisabledText);
    m_url->setElide(Label::Elide::Middle);

    m_accounts = addChild<RoundImageButton>("user", 26);
    m_accounts->setButtonSize(26);
    m_accounts->setIconSize(14);
    m_accounts->setToolTip(tr("GitHub accounts"));
    m_accounts->onClicked = [this] { if (onAccountsRequested) onAccountsRequested(); };
    m_external = addChild<RoundImageButton>("external", 26);
    m_external->setButtonSize(26);
    m_external->setIconSize(14);
    m_external->setToolTip(tr("Open in Browser"));
    m_external->onClicked = [this] { openExternal(); };
    m_close = addChild<RoundImageButton>("close", 26);
    m_close->setButtonSize(26);
    m_close->setIconSize(14);
    m_close->setToolTip(tr("Close"));
    m_close->onClicked = [this] {
        closePanel();
        if (onCloseRequested)
            onCloseRequested();
    };

}

GitHubPanel::~GitHubPanel() = default;

void GitHubPanel::ensureWebView()
{
    if (m_web)
        return;
#ifdef CUTEGIT_HAVE_WEBKIT
    m_web = addChild<WebPageView>();
    m_web->onNavigationChanged = [this](std::string title, std::string url, std::string error) {
        updateNavigation(std::move(title), std::move(url), std::move(error));
    };
#else
    m_web = addChild<WebPageView>();
#endif
}

void GitHubPanel::open(std::string url)
{
    ensureWebView();
    setVisible(true);
    if (m_web) {
        m_web->setPageVisible(true);
        if (!url.empty())
            m_web->load(std::move(url));
    }
    requestLayout();
    requestPaint();
}

void GitHubPanel::closePanel()
{
    if (!isVisible())
        return;
    setVisible(false);
    if (m_web)
        m_web->setPageVisible(false);
}

void GitHubPanel::updateNavigation(std::string title, std::string url, std::string error)
{
    if (!title.empty())
        m_title->setText(std::move(title));
    if (!url.empty()) {
        m_urlText = std::move(url);
        m_url->setText(m_urlText);
    }
    if (!error.empty())
        m_title->setText(tr("Could not load GitHub"));
    m_title->setToolTip(m_title->text());
    m_url->setToolTip(m_urlText);
    if (m_web) {
        m_back->setEnabled(m_web->canGoBack());
        m_forward->setEnabled(m_web->canGoForward());
    }
    requestLayout();
    requestPaint();
}

void GitHubPanel::goBack()
{
    if (m_web)
        m_web->goBack();
}

void GitHubPanel::goForward()
{
    if (m_web)
        m_web->goForward();
}

void GitHubPanel::reload()
{
    if (m_web)
        m_web->reload();
}

void GitHubPanel::openExternal()
{
    if (onOpenExternalRequested)
        onOpenExternalRequested();
    else
        cutefish::base::Process::startDetached("xdg-open", {m_urlText});
}

void GitHubPanel::layout()
{
    const double width = geometry().width;
    const double height = geometry().height;
    const double button = 26;
    const double top = std::round((kHeaderHeight - button) / 2);
    m_back->setGeometry({8, top, button, button});
    m_forward->setGeometry({36, top, button, button});
    m_reload->setGeometry({64, top, button, button});
    m_close->setGeometry({width - 34, top, button, button});
    m_external->setGeometry({width - 64, top, button, button});
    m_accounts->setGeometry({width - 94, top, button, button});

    const double left = 100;
    const double right = width - 102;
    m_title->setGeometry({left, 6, std::max(0.0, right - left), 22});
    m_url->setGeometry({left, 27, std::max(0.0, right - left), 16});
    if (m_web)
        m_web->setGeometry({0, kHeaderHeight, width, std::max(0.0, height - kHeaderHeight)});
}

void GitHubPanel::paint(Painter& painter)
{
    Panel::paint(painter);
    painter.save();
    painter.clipRoundedRect(localRect(), Theme::current().bigRadius, themeCorners());
    painter.fillRect({0, 0, geometry().width, kHeaderHeight}, color(CuteColor::GlassHeader));
    painter.restore();
    painter.drawHorizontalLine(0, kHeaderHeight - 1, geometry().width, color(CuteColor::GlassBorder));
}

} // namespace cutegit
