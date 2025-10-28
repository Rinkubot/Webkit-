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

#import "config.h"
#import "CoreIPCDDSecureActionContext.h"

#import <pal/cocoa/DataDetectorsCoreSoftLink.h>
#import <pal/mac/DataDetectorsSoftLink.h>

#if PLATFORM(MAC) && HAVE(WK_SECURE_CODING_DATA_DETECTORS)

@interface DDSecureActionContext(WKSecureCoding)
- (NSDictionary *)_webKitPropertyListData;
- (instancetype)_initWithWebKitPropertyListData:(NSDictionary *)plist;
@end

namespace WebKit {

CoreIPCDDSecureActionContext::CoreIPCDDSecureActionContext(DDSecureActionContext * object)
{
    RetainPtr dictionary = [object _webKitPropertyListData];

WTF_ALLOW_UNSAFE_BUFFER_USAGE_BEGIN
    NSValue *highlightFrame = [dictionary.get() objectForKey:@"highlightFrame"];
    if ([highlightFrame isKindOfClass:[NSValue class]]) {
        if (!strcmp(highlightFrame.objCType, @encode(NSRect))) { // NOLINT
            NSRect r = [highlightFrame rectValue];
            m_data.highlightFrame = WebCore::enclosingIntRect(r);
        }
    }

    NSValue *aimFrame = [dictionary.get() objectForKey:@"aimFrame"];
    if ([aimFrame isKindOfClass:[NSValue class]]) {
        if (!strcmp(aimFrame.objCType, @encode(NSRect))) { // NOLINT
            NSRect r = [aimFrame rectValue];
            m_data.aimFrame = WebCore::enclosingIntRect(r);
        }
    }
WTF_ALLOW_UNSAFE_BUFFER_USAGE_END

    NSString *eventTitle = [dictionary.get() objectForKey:@"eventTitle"];
    if ([eventTitle isKindOfClass:NSString.class])
        m_data.eventTitle = eventTitle;

    NSString *leadingText = [dictionary.get() objectForKey:@"leadingText"];
    if ([leadingText isKindOfClass:NSString.class])
        m_data.leadingText = leadingText;

    NSString *trailingText = [dictionary.get() objectForKey:@"trailingText"];
    if ([trailingText isKindOfClass:NSString.class])
        m_data.trailingText = trailingText;

    NSString *coreSpotlightUniqueIdentifier = [dictionary.get() objectForKey:@"coreSpotlightUniqueIdentifier"];
    if ([coreSpotlightUniqueIdentifier isKindOfClass:NSString.class])
        m_data.coreSpotlightUniqueIdentifier = coreSpotlightUniqueIdentifier;

    NSDate *referenceDate = [dictionary.get() objectForKey:@"referenceDate"];
    if ([referenceDate isKindOfClass:NSDate.class])
        m_data.referenceDate = referenceDate;

    NSString *hostUUID = [dictionary.get() objectForKey:@"hostUUID"];
    if ([hostUUID isKindOfClass:NSString.class])
        m_data.hostUUID = hostUUID;

    NSString *authorABUUID = [dictionary.get() objectForKey:@"authorABUUID"];
    if ([authorABUUID isKindOfClass:NSString.class])
        m_data.authorABUUID = authorABUUID;

    NSString *authorEmailAddress = [dictionary.get() objectForKey:@"authorEmailAddress"];
    if ([authorEmailAddress isKindOfClass:NSString.class])
        m_data.authorEmailAddress = authorEmailAddress;

    NSString *authorName = [dictionary.get() objectForKey:@"authorName"];
    if ([authorName isKindOfClass:NSString.class])
        m_data.authorName = authorName;

    NSURL *url = [dictionary.get() objectForKey:@"url"];
    if ([url isKindOfClass:NSURL.class])
        m_data.url = url;

    NSString *matchedString = [dictionary.get() objectForKey:@"matchedString"];
    if ([matchedString isKindOfClass:NSString.class])
        m_data.matchedString = matchedString;

    NSArray *allResults = [dictionary.get() objectForKey:@"allResults"];
    if ([allResults isKindOfClass:NSArray.class]) {
        Vector<RetainPtr<DDScannerResult>> result;
        result.reserveInitialCapacity(allResults.count);
        for (id item in allResults) {
            if ([item isKindOfClass:PAL::getDDScannerResultClassSingleton()])
                result.append((DDScannerResult *)item);
        };
        m_data.allResults = WTFMove(result);
    }

    NSArray *groupAllResults = [dictionary.get() objectForKey:@"groupAllResults"];
    if ([groupAllResults isKindOfClass:NSArray.class]) {
        Vector<RetainPtr<DDScannerResult>> result;
        result.reserveInitialCapacity(groupAllResults.count);
        for (id item in groupAllResults) {
            if ([item isKindOfClass:PAL::getDDScannerResultClassSingleton()])
                result.append((DDScannerResult *)item);
        };
        m_data.groupAllResults = WTFMove(result);
    }

    NSNumber *groupCategory = [dictionary.get() objectForKey:@"groupCategory"];
    if ([groupCategory isKindOfClass:NSNumber.class])
        m_data.groupCategory = groupCategory;

    NSString *groupTranscript = [dictionary.get() objectForKey:@"groupTranscript"];
    if ([groupTranscript isKindOfClass:NSString.class])
        m_data.groupTranscript = groupTranscript;

    NSString *selectionString = [dictionary.get() objectForKey:@"selectionString"];
    if ([selectionString isKindOfClass:NSString.class])
        m_data.selectionString = selectionString;

    DDScannerResult *mainResult = [dictionary.get() objectForKey:@"mainResult"];
    if ([mainResult isKindOfClass:PAL::getDDScannerResultClassSingleton()])
        m_data.mainResult = mainResult;

    NSNumber *immediate = [dictionary.get() objectForKey:@"immediate"];
    if ([immediate isKindOfClass:NSNumber.class])
        m_data.immediate = immediate;

    NSNumber *isRightClick = [dictionary.get() objectForKey:@"isRightClick"];
    if ([isRightClick isKindOfClass:NSNumber.class])
        m_data.isRightClick = isRightClick;

    NSPersonNameComponents *authorNameComponents = [dictionary.get() objectForKey:@"authorNameComponents"];
    if ([authorNameComponents isKindOfClass:[NSPersonNameComponents class]])
        m_data.authorNameComponents = authorNameComponents;

    NSNumber *bypassScreentimeContactShield = [dictionary.get() objectForKey:@"bypassScreentimeContactShield"];
    if ([bypassScreentimeContactShield isKindOfClass:NSNumber.class])
        m_data.bypassScreentimeContactShield = bypassScreentimeContactShield;
}

CoreIPCDDSecureActionContext::CoreIPCDDSecureActionContext(CoreIPCDDSecureActionContextData&& data)
: m_data(WTFMove(data)) { }

RetainPtr<id> CoreIPCDDSecureActionContext::toID() const
{
    RetainPtr dict = adoptNS([[NSMutableDictionary alloc] initWithCapacity:23]);

    [dict setObject:[NSValue valueWithRect:m_data.highlightFrame] forKey:@"highlightFrame"];
    [dict setObject:[NSValue valueWithRect:m_data.aimFrame] forKey:@"aimFrame"];

    if (m_data.eventTitle)
        [dict setObject:m_data.eventTitle.get() forKey:@"eventTitle"];
    if (m_data.leadingText)
        [dict setObject:m_data.leadingText.get() forKey:@"leadingText"];
    if (m_data.trailingText)
        [dict setObject:m_data.trailingText.get() forKey:@"trailingText"];
    if (m_data.coreSpotlightUniqueIdentifier)
        [dict setObject:m_data.coreSpotlightUniqueIdentifier.get() forKey:@"coreSpotlightUniqueIdentifier"];
    if (m_data.referenceDate)
        [dict setObject:m_data.referenceDate.get() forKey:@"referenceDate"];
    if (m_data.hostUUID)
        [dict setObject:m_data.hostUUID.get() forKey:@"hostUUID"];
    if (m_data.authorABUUID)
        [dict setObject:m_data.authorABUUID.get() forKey:@"authorABUUID"];
    if (m_data.authorEmailAddress)
        [dict setObject:m_data.authorEmailAddress.get() forKey:@"authorEmailAddress"];
    if (m_data.authorName)
        [dict setObject:m_data.authorName.get() forKey:@"authorName"];
    if (m_data.url)
        [dict setObject:m_data.url.get() forKey:@"url"];
    if (m_data.matchedString)
        [dict setObject:m_data.matchedString.get() forKey:@"matchedString"];
    if (m_data.allResults) {
        RetainPtr arr = [NSMutableArray arrayWithCapacity:m_data.allResults->size()];
        for (auto& element : *m_data.allResults)
            [arr addObject:element.get()];
        [dict setObject:arr.get() forKey:@"allResults"];
    }
    RetainPtr grpArr = [NSMutableArray arrayWithCapacity:m_data.groupAllResults.size()];
    for (auto& element : m_data.groupAllResults)
        [grpArr addObject:element.get()];
    [dict setObject:grpArr.get() forKey:@"groupAllResults"];
    if (m_data.groupCategory)
        [dict setObject:m_data.groupCategory.get() forKey:@"groupCategory"];
    if (m_data.groupTranscript)
        [dict setObject:m_data.groupTranscript.get() forKey:@"groupTranscript"];
    if (m_data.selectionString)
        [dict setObject:m_data.selectionString.get() forKey:@"selectionString"];
    if (m_data.mainResult)
        [dict setObject:m_data.mainResult->get() forKey:@"mainResult"];
    if (m_data.immediate)
        [dict setObject:m_data.immediate.get() forKey:@"immediate"];
    if (m_data.isRightClick)
        [dict setObject:m_data.isRightClick.get() forKey:@"isRightClick"];
    if (m_data.authorNameComponents)
        [dict setObject:m_data.authorNameComponents.get() forKey:@"authorNameComponents"];
    if (m_data.bypassScreentimeContactShield)
        [dict setObject:m_data.bypassScreentimeContactShield->get() forKey:@"bypassScreentimeContactShield"];

    return adoptNS([[PAL::getWKDDActionContextClassSingleton() alloc] _initWithWebKitPropertyListData:dict.get()]);
}

}

#endif // PLATFORM(MAC) && HAVE(WK_SECURE_CODING_DATA_DETECTORS)
