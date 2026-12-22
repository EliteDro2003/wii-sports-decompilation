#include <Pack/RPKernel/RPSysSystemWinMgr.h>
#include <Pack/RPKernel/RPSysTagProcessor.h>

#include <egg/util.h>

#include <nw4r/ut.h>

#include <cstdarg>
#include <cstring>
#include <cwchar>

RP_SINGLETON_IMPL(RPSysTagProcessor);

/**
 * @brief Colors for the font color tag
 */
static nw4r::ut::Color sFontColors[] = {
    nw4r::ut::Color::BLACK, nw4r::ut::Color::RED, nw4r::ut::Color::GREEN,
    nw4r::ut::Color::BLUE};

/**
 * @brief Constructor
 */
RPSysTagProcessor::RPSysTagProcessor() {}

/**
 * @brief Destructor
 */
RPSysTagProcessor::~RPSysTagProcessor() {}

/**
 * @brief Expands the tags in the specified string
 *
 * @param pStr String containing tags
 * @param[out] pBuffer Destination buffer
 * @param size Destination buffer size, in characters
 * @param[out] pWritten Number of characters written (optional)
 * @param argc Tag format argument count
 * @param ... Tag format arguments
 */
void RPSysTagProcessor::PreProcessEx(const wchar_t* pStr, wchar_t* pBuffer,
                                     u32 size, int* pWritten, int argc, ...) {
    std::va_list list;
    va_start(list, argc);
    PreProcessEx(pStr, pBuffer, size, pWritten, argc, list);
    va_end(list);
}

/**
 * @brief Expands the tags in the specified string
 *
 * @param pStr String containing tags
 * @param[out] pBuffer Destination buffer
 * @param size Destination buffer size, in characters
 * @param[out] pWritten Number of characters written (optional)
 * @param argc Tag format argument count
 * @param argv Tag format arguments
 */
void RPSysTagProcessor::PreProcessEx(const wchar_t* pStr, wchar_t* pBuffer,
                                     u32 size, int* pWritten, int argc,
                                     std::va_list argv) {
    const wchar_t* pSrc = pStr;
    wchar_t* pDst = pBuffer;
    int arg = 0;

    while (true) {
        if (*pSrc == L'\0') {
            *pDst = L'\0';
            break;
        }

        if (*pSrc == cTagMark) {
            u8 length = 0;
            u32 tag = 0;
            void* pParam = NULL;

            EGG::MsgRes::analyzeTag(*pSrc, pSrc + 1, &length, &tag, &pParam);

            if ((tag & cTagGroupMask) == 0) {
                if (argc > arg) {
                    const wchar_t* pArg = va_arg(argv, const wchar_t*);

                    std::memcpy(pDst, pArg,
                                std::wcslen(pArg) * sizeof(wchar_t));

                    arg++;
                    pDst += std::wcslen(pArg);
                }
            } else if (tag == cTag_WindowDelay) {
                RP_GET_INSTANCE(RPSysSystemWinMgr)
                    ->setWaitFrame(*static_cast<u16*>(pParam));
            } else if (tag == cTag_WindowDefaultCursor) {
                RP_GET_INSTANCE(RPSysSystemWinMgr)
                    ->setDefaultCursor(static_cast<RPSysSystemWinMgr::E_BUTTON>(
                        *static_cast<u8*>(pParam)));
            } else if (tag == cTag_WindowButtonSE) {
                RP_GET_INSTANCE(RPSysSystemWinMgr)
                    ->setButtonSE(static_cast<RPSysSystemWinMgr::E_BUTTON>(
                                      *static_cast<u8*>(pParam)),
                                  true);
            } else if (tag == cTag_WindowAlign) {
                RP_GET_INSTANCE(RPSysSystemWinMgr)
                    ->setAlign(static_cast<RPSysSystemWinMgr::E_ALIGN>(
                        *static_cast<u8*>(pParam)));
            } else {
                // Tag is processed later, while drawing the text
                std::memcpy(pDst, pSrc, length + sizeof(wchar_t));
                pDst += length / sizeof(wchar_t) + 1;
            }

            pSrc += length / sizeof(wchar_t) + 1;
        } else {
            *pDst = *pSrc;
            pSrc++;
            pDst++;
        }

        if (size <= pDst - pBuffer) {
            pBuffer[size - 1] = L'\0';
            break;
        }
    }

    if (pWritten != NULL) {
        *pWritten = pDst - pBuffer;
    }
}

/**
 * @brief Processes a control character
 *
 * @param ch Control character
 * @param pContext Print context
 * @return Operation to perform
 */
RPSysTagProcessor::Operation
RPSysTagProcessor::Process(u16 ch, ContextType* pContext) {
    return RuntimeProcess(NULL, ch, pContext);
}

/**
 * @brief Processes a control character while calculating the text size
 *
 * @param[out] pRect Text bounding box
 * @param ch Control character
 * @param pContext Print context
 * @return Operation to perform
 */
RPSysTagProcessor::Operation
RPSysTagProcessor::CalcRect(nw4r::ut::Rect* pRect, u16 ch,
                            ContextType* pContext) {
    return RuntimeProcess(pRect, ch, pContext);
}

/**
 * @brief Processes a string tag
 *
 * @param[out] pRect Text bounding box
 * @param ch Control character
 * @param pContext Print context
 * @return Operation to perform
 */
RPSysTagProcessor::Operation
RPSysTagProcessor::RuntimeProcess(nw4r::ut::Rect* pRect, u16 ch,
                                  ContextType* pContext) {
    if (ch != cTagMark) {
        if (pRect != NULL) {
            return TagProcessorBase::CalcRect(pRect, ch, pContext);
        }

        return TagProcessorBase::Process(ch, pContext);
    }

    u8 length = 0;
    u32 tag = 0;
    void* pParam = NULL;

    EGG::MsgRes::analyzeTag(ch, pContext->str, &length, &tag, &pParam);

    switch (static_cast<ETag>(tag)) {
    case cTag_BeginSentence: {
        ProcessTagBeginSentence(pRect, pContext, length, pParam);
        break;
    }

    case cTag_FontColor: {
        ProcessTagFontColor(pRect, pContext, length, pParam);
        break;
    }

    case cTag_FontSize: {
        ProcessTagFontSize(pRect, pContext, length, pParam);
        break;
    }

    case cTag_Ruby: {
        ProcessTagRuby(pRect, pContext, length, pParam);
        break;
    }
    }

    pContext->str += length / sizeof(wchar_t);
    return OPERATION_DEFAULT;
}

/**
 * @brief Capitalizes the first letter after the tag
 */
void RPSysTagProcessor::ProcessTagBeginSentence(nw4r::ut::Rect* /* pRect */,
                                                ContextType* pContext,
                                                u8 length, void* /* pParam */) {
    wchar_t* pChar = reinterpret_cast<wchar_t*>(
        reinterpret_cast<u8*>(const_cast<wchar_t*>(pContext->str)) + length);

    if (*pChar >= L'a' && *pChar <= L'z') {
        *pChar -= L'a' - L'A';
    }
}

/**
 * @brief Changes the text color
 */
void RPSysTagProcessor::ProcessTagFontColor(nw4r::ut::Rect* /* pRect */,
                                            ContextType* pContext,
                                            u8 /* length */, void* pParam) {
    u8 idx = *static_cast<u8*>(pParam);

    const nw4r::ut::Color& rFontColor = sFontColors[idx];

    GXColor color;
    color.r = rFontColor.r;
    color.g = rFontColor.g;
    color.b = rFontColor.b;
    color.a = pContext->writer->GetTextColor().a;

    pContext->writer->SetTextColor(color);
}

/**
 * @brief Changes the text scale
 */
void RPSysTagProcessor::ProcessTagFontSize(nw4r::ut::Rect* /* pRect */,
                                           ContextType* pContext,
                                           u8 /* length */, void* pParam) {
    u16 size = *static_cast<u16*>(pParam);

    if (size == 0) {
        size = 50;
    }

    f32 x = size / 100.0f;
    f32 y = size / 100.0f;
    pContext->writer->SetScale(x, y);
}

/**
 * @brief Draws text with its reading (furigana) above it
 */
void RPSysTagProcessor::ProcessTagRuby(nw4r::ut::Rect* pRect,
                                       ContextType* pContext, u8 length,
                                       void* pParam) {
    if (!(pContext->flags & ContextType::FLAGS_CHARSPACE)) {
        pContext->writer->MoveCursorX(pContext->writer->GetCharSpace());
    }

    // Tag size, tag ID, ruby scale, and base text length precede the ruby text
    u8* pHeader = static_cast<u8*>(pParam);
    u8 rubyLen = (length - 6u) / sizeof(wchar_t);
    const wchar_t* pRuby = reinterpret_cast<const wchar_t*>(pHeader + 2);
    const wchar_t* pBase = pRuby + rubyLen;
    u8 baseLen = pHeader[1];

    nw4r::ut::WideTextWriter ruby = *pContext->writer;
    ruby.SetDrawFlag(nw4r::ut::WideTextWriter::DRAWFLAG_MASK_ALIGN_V);
    ruby.SetCharSpace(0.0f);
    ruby.SetLineSpace(0.0f);

    u8 scale = pHeader[0];
    if (scale == 0) {
        ruby.SetScale(ruby.GetScaleH() * 0.5f, ruby.GetScaleV() * 0.5f);
    } else {
        ruby.SetScale(scale * ruby.GetScaleH() / 100.0f,
                      scale * ruby.GetScaleV() / 100.0f);
    }

    f32 rubyWidth = ruby.CalcStringWidth(pRuby, rubyLen);
    f32 baseWidth = pContext->writer->CalcStringWidth(pBase, baseLen);
    f32 diff = baseWidth - rubyWidth;

    f32 x = pContext->writer->GetCursorX();
    f32 y = pContext->writer->GetCursorY();

    // Spread the ruby text across the base text
    if (0.0f < diff) {
        f32 space = diff / (rubyLen / 2);
        x += space / 2.0f;
        ruby.SetCharSpace(space);
    }

    f32 descent = ruby.GetFontDescent();
    f32 ascent = pContext->writer->GetFontAscent();
    y -= ascent + descent;
    ruby.SetCursor(x, y);

    if (pRect == NULL) {
        ruby.Print(pRuby, rubyLen);
    }

    u32 drawFlag = pContext->writer->GetDrawFlag();
    pContext->writer->SetDrawFlag(
        nw4r::ut::WideTextWriter::DRAWFLAG_MASK_ALIGN_V);

    // Center the base text below the ruby text
    if (0.0f > diff) {
        pContext->writer->MoveCursorX(-diff / 2.0f);
    }

    if (pRect == NULL) {
        pContext->writer->Print(pBase, baseLen);
    }

    if (0.0f > diff) {
        pContext->writer->MoveCursorX(-diff / 2.0f);
    }

    pContext->writer->SetDrawFlag(drawFlag);

    if (pRect != NULL) {
        f32 width = rubyWidth < baseWidth ? baseWidth : rubyWidth;

        if (!(pContext->flags & ContextType::FLAGS_CHARSPACE)) {
            pRect->right =
                pRect->left + (width + pContext->writer->GetCharSpace());
        } else {
            pRect->right = pRect->left + width;
        }

        pRect->bottom = pRect->top + pContext->writer->GetFontHeight();
    }

    pContext->str += baseLen;
}
