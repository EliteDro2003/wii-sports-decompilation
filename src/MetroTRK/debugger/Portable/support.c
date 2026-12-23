#include <MetroTRK.h>

#include <MetroTRK/gamedev/gdev_cc.h>

// The most data in one message
#define kMaxAccessSize 0x800

// How often to look for an answer
#define kPollCount 79999980

DSError TRKSuppAccessFile(u32 handle, u8* data, size_t* count, TRKIOResult* ioResult,
                          BOOL wait, BOOL read) {
    u16 replyLength;
    TRKMessageBuffer* replyBuf;
    u32 replyResult;
    int replyId;
    int id;
    DSError err;
    TRKPacket packet;
    u32 length;
    u32 done;
    BOOL stop;
    TRKMessageBuffer* buf;

    if (data == NULL || *count == 0) {
        return kInvalidParameter;
    }

    *ioResult = kDSIONoError;
    stop = FALSE;
    done = 0;
    err = kNoError;

    while (!stop && done < *count && err == kNoError &&
           *ioResult == kDSIONoError) {
        TRK_memset(&packet, 0, kPacketSize);

        if (*count - done > kMaxAccessSize) {
            length = kMaxAccessSize;
        } else {
            length = *count - done;
        }

        packet.command = read ? kDSReadFile : kDSWriteFile;
        packet.length = read ? kPacketSize : length + kPacketSize;
        packet.u.access.handle = handle;
        packet.u.access.dataLength = length;

        TRKGetFreeBuffer(&id, &buf);
        err = TRKAppendBuffer_ui8(buf, (u8*)&packet, kPacketSize);

        if (!read && err == kNoError) {
            err = TRKAppendBuffer_ui8(buf, data + done, length);
        }

        if (err == kNoError) {
            if (wait) {
                BOOL fromConsole = read && handle == 0;

                err = TRKRequestSend(buf, &replyId, read ? 5 : 5, 3, fromConsole == FALSE);

                if (err == kNoError) {
                    replyBuf = TRKGetBuffer(replyId);
                }

                replyResult =
                    (u8)TRKMessageBufferGet(replyBuf, TRKPacket, 0).u.file.result;
                replyLength = TRKMessageBufferGet(replyBuf, TRKPacket, 0)
                                  .u.file.dataLength;

                if (read && err == kNoError && replyLength <= length) {
                    TRKSetBufferPosition(replyBuf, kPacketSize);
                    err = TRKReadBuffer_ui8(replyBuf, data + done, replyLength);

                    if (err == kMsgReadOverflow) {
                        err = kNoError;
                    }
                }

                if (replyLength != length) {
                    length = replyLength;
                    stop = TRUE;
                }

                *ioResult = replyResult;
                TRKReleaseBuffer(replyId);
            } else {
                err = TRKMessageSend(buf);
            }
        }

        TRKReleaseBuffer(id);
        done += length;
    }

    *count = done;
    return err;
}

DSError TRKRequestSend(TRKMessageBuffer* buf, int* replyId, u32 minLength,
                       int retries, BOOL timeout) {
#pragma unused(minLength)
    DSError err = kNoError;
    TRKMessageBuffer* replyBuf;
    u32 polls;
    int tries;
    int command;
    int replyError;
    BOOL badReply = TRUE;

    *replyId = -1;

    for (tries = retries + 1; tries != 0 && *replyId == -1 && err == kNoError;
         tries--) {
        err = TRKMessageSend(buf);

        if (err == kNoError) {
            if (timeout) {
                polls = 0;
            }

            while (TRUE) {
                do {
                    *replyId = TRKTestForPacket();
                } while (*replyId == -1 && (!timeout || ++polls < kPollCount));

                if (*replyId == -1) {
                    break;
                }

                badReply = FALSE;

                replyBuf = TRKGetBuffer(*replyId);
                TRKSetBufferPosition(replyBuf, 0);
                OutputData(replyBuf->data, replyBuf->size);

                command = TRKMessageBufferGet(replyBuf, TRKPacket, 0).command;

                if ((u32)command >= kDSReply) {
                    break;
                }

                // A command, not the answer: the main loop handles it later
                TRKProcessInput(*replyId);
                *replyId = -1;
            }

            if (*replyId != -1) {
                if (replyBuf->size < kPacketSize) {
                    badReply = TRUE;
                }

                if (err == kNoError && !badReply) {
                    replyError = TRKMessageBufferGet(replyBuf, TRKPacket, 0)
                                     .u.reply.error;
                }

                if (err == kNoError && !badReply) {
                    if (command != kDSReply || replyError != 0) {
                        badReply = TRUE;
                    }
                }

                if (err != kNoError || badReply) {
                    TRKReleaseBuffer(*replyId);
                    *replyId = -1;
                }
            }
        }
    }

    if (*replyId == -1) {
        err = kNoReply;
    }

    return err;
}

DSError HandleOpenFileSupportRequest(const char* path, u8 mode, u32* handle,
                                     TRKIOResult* ioResult) {
    TRKPacket packet;
    int replyId;
    int id;
    TRKMessageBuffer* buf;
    DSError err;
    TRKMessageBuffer* replyBuf;

    TRK_memset(&packet, 0, kPacketSize);

    *handle = 0;

    packet.command = kDSOpenFile;
    packet.length = TRK_strlen(path) + 1 + kPacketSize;
    packet.u.open.mode = mode;
    packet.u.open.pathLength = TRK_strlen(path) + 1;

    TRKGetFreeBuffer(&id, &buf);
    err = TRKAppendBuffer_ui8(buf, (u8*)&packet, kPacketSize);

    if (err == kNoError) {
        err = TRKAppendBuffer_ui8(buf, (const u8*)path, TRK_strlen(path) + 1);
    }

    if (err == kNoError) {
        *ioResult = kDSIONoError;
        err = TRKRequestSend(buf, &replyId, 7, 3, FALSE);

        if (err == kNoError) {
            replyBuf = TRKGetBuffer(replyId);
        }

        *ioResult = TRKMessageBufferGet(replyBuf, TRKPacket, 0).u.file.result;
        *handle = TRKMessageBufferGet(replyBuf, TRKPacket, 0).u.file.handle;
        TRKReleaseBuffer(replyId);
    }

    TRKReleaseBuffer(id);
    return err;
}

DSError HandleCloseFileSupportRequest(u32 handle, TRKIOResult* ioResult) {
    TRKPacket packet;
    int replyId;
    int id;
    TRKMessageBuffer* buf;
    DSError err;
    TRKMessageBuffer* replyBuf;

    TRK_memset(&packet, 0, kPacketSize);

    packet.command = kDSCloseFile;
    packet.length = kPacketSize;
    packet.u.close.handle = handle;

    err = TRKGetFreeBuffer(&id, &buf);

    if (err == kNoError) {
        err = TRKAppendBuffer_ui8(buf, (u8*)&packet, kPacketSize);
    }

    if (err == kNoError) {
        *ioResult = kDSIONoError;
        err = TRKRequestSend(buf, &replyId, 3, 3, FALSE);

        if (err == kNoError) {
            replyBuf = TRKGetBuffer(replyId);
        }

        if (err == kNoError) {
            *ioResult =
                TRKMessageBufferGet(replyBuf, TRKPacket, 0).u.file.result;
        }

        TRKReleaseBuffer(replyId);
    }

    TRKReleaseBuffer(id);
    return err;
}

DSError HandlePositionFileSupportRequest(u32 handle, u32* position, u8 mode,
                                         TRKIOResult* ioResult) {
    TRKPacket packet;
    int replyId;
    int id;
    TRKMessageBuffer* buf;
    DSError err;
    TRKMessageBuffer* replyBuf;

    TRK_memset(&packet, 0, kPacketSize);

    packet.command = kDSPositionFile;
    packet.length = kPacketSize;
    packet.u.position.handle = handle;
    packet.u.position.position = *position;
    packet.u.position.mode = mode;

    err = TRKGetFreeBuffer(&id, &buf);

    if (err == kNoError) {
        err = TRKAppendBuffer_ui8(buf, (u8*)&packet, kPacketSize);
    }

    if (err == kNoError) {
        *ioResult = kDSIONoError;
        *position = -1;
        err = TRKRequestSend(buf, &replyId, 3, 3, FALSE);

        if (err == kNoError) {
            replyBuf = TRKGetBuffer(replyId);

            if (replyBuf != NULL) {
                *ioResult =
                    TRKMessageBufferGet(replyBuf, TRKPacket, 0).u.file.result;
                *position =
                    TRKMessageBufferGet(replyBuf, TRKPacket, 0).u.file.position;
            }
        }

        TRKReleaseBuffer(replyId);
    }

    TRKReleaseBuffer(id);
    return err;
}
