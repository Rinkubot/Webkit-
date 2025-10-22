/*
 * Copyright (C) 2025 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "ChromeClient.h"
#include "DataListSuggestionPicker.h"
#include "DateTimeChooser.h"
#include "Icon.h"
#include "IntRect.h"
#include "PointerCharacteristics.h"
#include <optional>
#include <wtf/Function.h>
#include <wtf/OptionSet.h>

#if PLATFORM(IOS_FAMILY)
#include <WebCore/PlatformLayer.h>
#include <WebCore/WKContentObservation.h>
#define NSResponder WAKResponder
#ifndef __OBJC__
class WAKResponder;
#else
@class WAKResponder;
#endif
OBJC_CLASS NSData;
#endif

namespace WebCore {

class MockChromeClient final : public ChromeClient {
public:
    // --- Hardware Keyboard Attachment API ---
    bool isHardwareKeyboardAttached() const override { return m_attached; }

    void startHardwareKeyboardAttachmentNotifications(Function<void(bool)>&& callback) override
    {
        m_callback = WTFMove(callback);
        m_started = true;
    }

    void stopHardwareKeyboardAttachmentNotifications() override
    {
        m_started = false;
        m_callback = nullptr;
        ++m_stopCount;
    }

    // --- Test Control API ---
    void setAttached(bool attached) { m_attached = attached; }

    void fireAttachmentChanged(bool attached)
    {
        m_attached = attached;
        if (m_callback)
            m_callback(attached);
    }

    bool started() const { return m_started; }
    unsigned stopCount() const { return m_stopCount; }

    // --- ChromeClient Overrides (Stubbed) ---
    void addMessageToConsole(JSC::MessageSource, JSC::MessageLevel, const String&, unsigned, unsigned, const String&) override { }
    bool canRunBeforeUnloadConfirmPanel() override { return false; }
    bool canRunModal() const override { return false; }
    bool canShowDataListSuggestionLabels() const override { return false; }
    bool canTakeFocus(FocusDirection) const override { return true; }
    void chromeDestroyed() override { }
    RefPtr<ColorChooser> createColorChooser(ColorChooserClient&, const Color&) override { return nullptr; }
    RefPtr<DataListSuggestionPicker> createDataListSuggestionPicker(DataListSuggestionsClient&) override { return nullptr; }
    RefPtr<DateTimeChooser> createDateTimeChooser(DateTimeChooserClient&) override { return nullptr; }
    RefPtr<Icon> createIconForFiles(const Vector<String>&) override { return nullptr; }
    RefPtr<Page> createWindow(LocalFrame&, const String&, const WindowFeatures&, const NavigationAction&) override { return nullptr; }
    RefPtr<PopupMenu> createPopupMenu(PopupMenuClient&) const override { return nullptr; }
    RefPtr<SearchPopupMenu> createSearchPopupMenu(PopupMenuClient&) const override { return nullptr; }
    void closeWindow() override { }
    void contentsSizeChanged(LocalFrame&, const IntSize&) const override { }
    void didFinishLoadingImageForElement(HTMLImageElement&) override { }
    void exceededDatabaseQuota(LocalFrame&, const String&, DatabaseDetails) override { }
    void focus() override { }
    void focusedElementChanged(Element*, LocalFrame*, FocusOptions, BroadcastFocusedElement) override { }
    void focusedFrameChanged(Frame*) override { }
    bool hasAccessoryMousePointingDevice() const override { return false; }
    bool hoverSupportedByAnyAvailablePointingDevice() const override { return false; }
    bool hoverSupportedByPrimaryPointingDevice() const override { return false; }
    void intrinsicContentsSizeChanged(const IntSize&) const override { }
    void invalidateContentsAndRootView(const IntRect&) override { }
    void invalidateContentsForSlowScroll(const IntRect&) override { }
    void invalidateRootView(const IntRect&) override { }
    KeyboardUIMode keyboardUIMode() override { return { }; }
    void loadIconForFiles(const Vector<String>&, FileIconLoader&) override { }
    bool menubarVisible() const override { return false; }
    void mouseDidMoveOverElement(const HitTestResult&, OptionSet<PlatformEventModifier>, const String&, TextDirection) override { }
    void print(LocalFrame&, const StringWithDirection&) override { }
    bool runBeforeUnloadConfirmPanel(String&&, LocalFrame&) override { return false; }
    void runJavaScriptAlert(LocalFrame&, const String&) override { }
    bool runJavaScriptConfirm(LocalFrame&, const String&) override { return false; }
    bool runJavaScriptPrompt(LocalFrame&, const String&, const String&, String&) override { return false; }
    void runModal() override { }
    void runOpenPanel(LocalFrame&, FileChooser&) override { }
    void requestCookieConsent(CompletionHandler<void(CookieConsentDecisionResult)>&&) override { }
    IntPoint rootViewToScreen(const IntPoint&) const override { return { }; }
    IntRect rootViewToScreen(const IntRect&) const override { return { }; }
    IntRect rootViewToAccessibilityScreen(const IntRect&) const override { return { }; }
    void rootFrameAdded(const LocalFrame&) override { }
    void rootFrameRemoved(const LocalFrame&) override { }
    void scroll(const IntSize&, const IntRect&, const IntRect&) override { }
    bool scrollbarsVisible() const override { return false; }
    void setCursor(const Cursor&) override { }
    void setCursorHiddenUntilMouseMoves(bool) override { }
    void setNeedsOneShotDrawingSynchronization() override { }
    void setResizable(bool) override { }
    void setTextIndicator(const TextIndicatorData&) const override { }
    void setWindowRect(const FloatRect&) override { }
    bool selectItemAlignmentFollowsMenuWritingDirection() override { return false; }
    bool selectItemWritingDirectionIsNatural() override { return false; }
    IntPoint screenToRootView(const IntPoint&) const override { return { }; }
    void show() override { }
    bool statusbarVisible() const override { return false; }
    void takeFocus(FocusDirection) override { }
    void triggerRenderingUpdate() override { }
    void unfocus() override { }
    void updateTextIndicator(const TextIndicatorData&) const override { }
    bool toolbarsVisible() const override { return false; }
    PlatformPageClient platformPageClient() const override { return nullptr; }
    std::optional<PointerCharacteristics> pointerCharacteristicsOfPrimaryPointingDevice() const override { return std::nullopt; }
    OptionSet<PointerCharacteristics> pointerCharacteristicsOfAllAvailablePointingDevices() const override { return { }; }
    FloatRect pageRect() const override { return { }; }
    void attachRootGraphicsLayer(LocalFrame&, GraphicsLayer*) override { }
    void attachViewOverlayGraphicsLayer(GraphicsLayer*) override { }
    FloatRect windowRect() const override { return { }; }
    void wheelEventHandlersChanged(bool) override { }
    IntPoint accessibilityScreenToRootView(const IntPoint&) const override { return { }; }

#if PLATFORM(IOS_FAMILY)
    void addOrUpdateScrollingLayer(Node*, PlatformLayer*, PlatformLayer*, const IntSize&, bool, bool) override { }
    IntDegrees deviceOrientation() const override { return { }; }
    void didEndOverflowScroll() override { }
    void didFinishContentChangeObserving(LocalFrame&, WKContentChange) override { }
    void didLayout(LayoutType = NormalLayout) override { }
    void didReceiveMobileDocType(bool) override { }
    void didStartOverflowScroll() override { }
    bool isStopping() override { return false; }
    void notifyRevealedSelectionByScrollingFrame(LocalFrame&) override { }
    void removeScrollingLayer(Node*, PlatformLayer*, PlatformLayer*) override { }
    void relayAccessibilityNotification(String&&, RetainPtr<NSData>&&) const override { }
    void restoreFormNotifications() override { }
    void setNeedsScrollNotifications(LocalFrame&, bool) override { }
    bool showDataDetectorsUIForElement(const Element&, const Event&) override { return false; }
    void showPlaybackTargetPicker(bool, RouteSharingPolicy, const String&) override { }
    void suppressFormNotifications() override { }
    void webAppOrientationsUpdated() override { }
#endif

#if PLATFORM(WIN)
    void AXStartFrameLoad() override { }
    void AXFinishFrameLoad() override { }
#endif

#if PLATFORM(PLAYSTATION)
    void postAccessibilityNotification(WebCore::AccessibilityObject&, WebCore::AXNotification) override { };
    void postAccessibilityNodeTextChangeNotification(WebCore::AccessibilityObject*, WebCore::AXTextChange, unsigned, const String&) override { };
    void postAccessibilityFrameLoadingEventNotification(WebCore::AccessibilityObject*, WebCore::AXLoadingEvent) override { };
#endif

    // --- Type Identification ---
    bool isMockChromeClient() const override { return true; }

private:
    bool m_attached { true };
    bool m_started { false };
    unsigned m_stopCount { 0 };
    Function<void(bool)> m_callback;
};

} // namespace WebCore

namespace WTF {

template <>
struct TypeCastTraits<WebCore::MockChromeClient, WebCore::ChromeClient, true> {
    static bool isType(const WebCore::ChromeClient& client)
    {
        return client.isMockChromeClient();
    }
};

template <>
struct TypeCastTraits<const WebCore::MockChromeClient, const WebCore::ChromeClient, true> {
    static bool isType(const WebCore::ChromeClient& client)
    {
        return client.isMockChromeClient();
    }
};

template<>
struct TypeCastTraits<WebCore::MockChromeClient, WebCore::ChromeClient> {
    static bool isOfType(const WebCore::ChromeClient& client)
    {
        return client.isMockChromeClient();
    }
};

template<>
struct TypeCastTraits<const WebCore::MockChromeClient, const WebCore::ChromeClient> {
    static bool isOfType(const WebCore::ChromeClient& client)
    {
        return client.isMockChromeClient();
    }
};

} // namespace WTF
