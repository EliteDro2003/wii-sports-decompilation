#include <MetroTRK.h>

BOOL IsTRKConnected;

// Counts the messages of the nub. The name is a guess.
u32 g_CurrentSequence;

// Sends a reply without data. The name is a guess.
static void TRKReply(u8 replyError) {
    TRKPacket packet;

    TRK_memset(&packet, 0, kPacketSize);

    packet.command = kDSReply;
    packet.u.reply.sequence = g_CurrentSequence++;
    packet.length = kPacketSize;
    packet.u.reply.error = replyError;
    packet.u.reply.sequence = g_CurrentSequence++;

    TRKWriteUARTN(&packet, kPacketSize);
}

BOOL GetTRKConnected(void) {
    return IsTRKConnected;
}

void SetTRKConnected(BOOL connected) {
    IsTRKConnected = connected;
}

DSError TRKDoConnect(TRKMessageBuffer* buf) {
#pragma unused(buf)
    IsTRKConnected = TRUE;
    TRKReply(kReplyNoError);
    return kNoError;
}

DSError TRKDoDisconnect(TRKMessageBuffer* buf) {
#pragma unused(buf)
    TRKEvent event;

    IsTRKConnected = FALSE;
    TRKReply(kReplyNoError);

    TRKConstructEvent(&event, 1);
    TRKPostEvent(&event);
    return kNoError;
}

DSError TRKDoReset(TRKMessageBuffer* buf) {
#pragma unused(buf)
    TRKReply(kReplyNoError);
    __TRK_reset();
    return kNoError;
}

DSError TRKDoOverride(TRKMessageBuffer* buf) {
#pragma unused(buf)
    TRKReply(kReplyNoError);
    __TRK_copy_vectors();
    return kNoError;
}

DSError TRKDoVersions(TRKMessageBuffer* buf) {
#pragma unused(buf)
    return kNoError;
}

DSError TRKDoSupportMask(TRKMessageBuffer* buf) {
#pragma unused(buf)
    return kNoError;
}

DSError TRKDoReadMemory(TRKMessageBuffer* buf) {
    // Room for the bytes before an unaligned address
    u8 data[0x800 + 0x20] ALIGN(32);
    TRKPacket packet;
    size_t length;
    DSError err;
    u8 replyError;
    u8 options = TRKMessageBufferGet(buf, TRKPacket, 0).u.memory.options;
    u32 addr = TRKMessageBufferGet(buf, TRKPacket, 0).u.memory.addr;
    u16 size = TRKMessageBufferGet(buf, TRKPacket, 0).u.memory.length;

    if (options & kMemoryNoAccess) {
        TRKReply(kReplyUnsupportedOption);
        return kNoError;
    }

    length = size;
    err = TRKTargetAccessMemory(data, addr, &length,
                                options & kMemoryUserSpace ? FALSE : TRUE, TRUE);

    TRKResetBuffer(buf, FALSE);

    if (err == kNoError) {
        TRK_memset(&packet, 0, kPacketSize);

        packet.length = length + kPacketSize;
        packet.u.reply.error = err;
        packet.command = kDSReply;
        packet.u.reply.sequence = g_CurrentSequence++;

        TRKAppendBuffer(buf, &packet, kPacketSize);

        if (options & kMemoryKeepAlignment) {
            err = TRKAppendBuffer(buf, data + (addr & 0x1F), length);
        } else {
            err = TRKAppendBuffer(buf, data, length);
        }
    }

    if (err != kNoError) {
        switch (err) {
        case kExceptionInNub:
            replyError = kReplyExceptionInNub;
            break;
        case kInvalidMemory:
            replyError = kReplyInvalidMemory;
            break;
        case kInvalidProcess:
            replyError = kReplyInvalidProcess;
            break;
        case kInvalidThread:
            replyError = kReplyInvalidThread;
            break;
        case kOsError:
            replyError = kReplyOsError;
            break;
        default:
            replyError = kReplyUnknownError;
            break;
        }

        TRKReply(replyError);
        return kNoError;
    }

    return TRKMessageSend(buf);
}

DSError TRKDoWriteMemory(TRKMessageBuffer* buf) {
    u8 data[0x800 + 0x20] ALIGN(32);
    TRKPacket packet;
    size_t length;
    DSError err;
    u8 replyError;
    u8 options = TRKMessageBufferGet(buf, TRKPacket, 0).u.memory.options;
    u32 addr = TRKMessageBufferGet(buf, TRKPacket, 0).u.memory.addr;
    u16 size = TRKMessageBufferGet(buf, TRKPacket, 0).u.memory.length;

    if (options & kMemoryNoAccess) {
        TRKReply(kReplyUnsupportedOption);
        return kNoError;
    }

    length = size;
    TRKSetBufferPosition(buf, kPacketSize);
    TRKReadBuffer(buf, data, length);

    err = TRKTargetAccessMemory(data, addr, &length,
                                options & kMemoryUserSpace ? FALSE : TRUE, FALSE);

    TRKResetBuffer(buf, FALSE);

    if (err == kNoError) {
        TRK_memset(&packet, 0, kPacketSize);

        packet.length = kPacketSize;
        packet.command = kDSReply;
        packet.u.reply.error = err;
        packet.u.reply.sequence = g_CurrentSequence++;

        err = TRKAppendBuffer(buf, &packet, kPacketSize);
    }

    if (err != kNoError) {
        switch (err) {
        case kExceptionInNub:
            replyError = kReplyExceptionInNub;
            break;
        case kInvalidMemory:
            replyError = kReplyInvalidMemory;
            break;
        case kInvalidProcess:
            replyError = kReplyInvalidProcess;
            break;
        case kInvalidThread:
            replyError = kReplyInvalidThread;
            break;
        case kOsError:
            replyError = kReplyOsError;
            break;
        default:
            replyError = kReplyUnknownError;
            break;
        }

        TRKReply(replyError);
        return kNoError;
    }

    return TRKMessageSend(buf);
}

DSError TRKDoReadRegisters(TRKMessageBuffer* buf) {
    TRKPacket packet;
    size_t size;
    DSError err;
    u8 replyError;
    u16 first = TRKMessageBufferGet(buf, TRKPacket, 0).u.registers.first;
    u16 last = TRKMessageBufferGet(buf, TRKPacket, 0).u.registers.last;

    if (first > last) {
        TRKReply(kReplyInvalidRegister);
        return kNoError;
    }

    packet.command = kDSReply;
    packet.length = kPacketSize + sizeof(TRKCPUState) - 8;
    packet.u.reply.sequence = g_CurrentSequence++;

    TRKResetBuffer(buf, FALSE);
    TRKAppendBuffer_ui8(buf, (u8*)&packet, kPacketSize);

    // Always all registers
    err = TRKTargetAccessDefault(0, 36, buf, &size, TRUE);

    if (err == kNoError) {
        err = TRKTargetAccessFP(0, 33, buf, &size, TRUE);
    }

    if (err == kNoError) {
        err = TRKTargetAccessExtended1(0, 96, buf, &size, TRUE);
    }

    if (err == kNoError) {
        err = TRKTargetAccessExtended2(0, 31, buf, &size, TRUE);
    }

    if (err != kNoError) {
        switch (err) {
        case kUnsupportedOption:
            replyError = kReplyUnsupportedOption;
            break;
        case kInvalidRegister:
            replyError = kReplyInvalidRegister;
            break;
        case kExceptionInNub:
            replyError = kReplyExceptionInNub;
            break;
        case kInvalidProcess:
            replyError = kReplyInvalidProcess;
            break;
        case kInvalidThread:
            replyError = kReplyInvalidThread;
            break;
        case kOsError:
            replyError = kReplyOsError;
            break;
        default:
            replyError = kReplyUnknownError;
            break;
        }

        TRKReply(replyError);
        return kNoError;
    }

    return TRKMessageSend(buf);
}

DSError TRKDoWriteRegisters(TRKMessageBuffer* buf) {
    TRKPacket packet;
    size_t size;
    DSError err;
    u8 replyError;
    u8 set = TRKMessageBufferGet(buf, TRKPacket, 0).u.registers.set;
    u16 first = TRKMessageBufferGet(buf, TRKPacket, 0).u.registers.first;
    u16 last = TRKMessageBufferGet(buf, TRKPacket, 0).u.registers.last;

    TRKSetBufferPosition(buf, 0);

    if (first > last) {
        TRKReply(kReplyInvalidRegister);
        return kNoError;
    }

    TRKSetBufferPosition(buf, kPacketSize);

    switch (set) {
    case 0:
        err = TRKTargetAccessDefault(first, last, buf, &size, FALSE);
        break;
    case 1:
        err = TRKTargetAccessFP(first, last, buf, &size, FALSE);
        break;
    case 2:
        err = TRKTargetAccessExtended1(first, last, buf, &size, FALSE);
        break;
    case 3:
        err = TRKTargetAccessExtended2(first, last, buf, &size, FALSE);
        break;
    default:
        err = kUnsupportedOption;
        break;
    }

    TRKResetBuffer(buf, FALSE);

    if (err == kNoError) {
        TRK_memset(&packet, 0, kPacketSize);

        packet.length = kPacketSize;
        packet.command = kDSReply;
        packet.u.reply.error = err;
        packet.u.reply.sequence = g_CurrentSequence++;

        err = TRKAppendBuffer(buf, &packet, kPacketSize);
    }

    if (err != kNoError) {
        switch (err) {
        case kUnsupportedOption:
            replyError = kReplyUnsupportedOption;
            break;
        case kInvalidRegister:
            replyError = kReplyInvalidRegister;
            break;
        case kMsgReadOverflow:
            replyError = kReplyBadLength;
            break;
        case kExceptionInNub:
            replyError = kReplyExceptionInNub;
            break;
        case kInvalidProcess:
            replyError = kReplyInvalidProcess;
            break;
        case kInvalidThread:
            replyError = kReplyInvalidThread;
            break;
        case kOsError:
            replyError = kReplyOsError;
            break;
        default:
            replyError = kReplyUnknownError;
            break;
        }

        TRKReply(replyError);
        return kNoError;
    }

    return TRKMessageSend(buf);
}

DSError TRKDoContinue(TRKMessageBuffer* buf) {
#pragma unused(buf)
    if (!TRKTargetStopped()) {
        TRKReply(kReplyNotStopped);
        return kNoError;
    }

    TRKReply(kReplyNoError);
    return TRKTargetContinue();
}

DSError TRKDoStep(TRKMessageBuffer* buf) {
    DSError err;
    u8 option;
    u8 count;
    u32 start;
    u32 end;
    u32 pc;

    TRKSetBufferPosition(buf, 0);

    option = TRKMessageBufferGet(buf, TRKPacket, 0).u.step.option;
    start = TRKMessageBufferGet(buf, TRKPacket, 0).u.step.start;
    end = TRKMessageBufferGet(buf, TRKPacket, 0).u.step.end;

    switch (option) {
    case kStepIntoCount:
    case kStepOverCount:
        count = TRKMessageBufferGet(buf, TRKPacket, 0).u.step.count;

        if (count < 1) {
            TRKReply(kReplyBadStep);
            return kNoError;
        }
        break;
    case kStepIntoRange:
    case kStepOverRange:
        pc = TRKTargetGetPC();

        if (pc < start || pc > end) {
            TRKReply(kReplyBadStep);
            return kNoError;
        }
        break;
    default:
        TRKReply(kReplyUnsupportedOption);
        return kNoError;
    }

    if (!TRKTargetStopped()) {
        TRKReply(kReplyNotStopped);
        return kNoError;
    }

    TRKReply(kReplyNoError);
    err = kNoError;

    switch (option) {
    case kStepIntoCount:
    case kStepOverCount:
        err = TRKTargetSingleStep(count, option == kStepOverCount);
        break;
    case kStepIntoRange:
    case kStepOverRange:
        err = TRKTargetStepOutOfRange(start, end, option == kStepOverRange);
        break;
    }

    return err;
}

DSError TRKDoStop(TRKMessageBuffer* buf) {
#pragma unused(buf)
    u8 replyError;

    switch (TRKTargetStop()) {
    case kNoError:
        replyError = kReplyNoError;
        break;
    case kInvalidProcess:
        replyError = kReplyInvalidProcess;
        break;
    case kInvalidThread:
        replyError = kReplyInvalidThread;
        break;
    case kOsError:
        replyError = kReplyOsError;
        break;
    default:
        replyError = kReplyError;
        break;
    }

    TRKReply(replyError);
    return kNoError;
}

DSError TRKDoSetOption(TRKMessageBuffer* buf) {
    u8 value = TRKMessageBufferGet(buf, TRKPacket, 0).u.setOption.value;

    if (TRKMessageBufferGet(buf, TRKPacket, 0).u.setOption.option == 1) {
        usr_puts_serial("\nMetroTRK Option : SerialIO - ");

        if (value) {
            usr_puts_serial("Enable\n");
        } else {
            usr_puts_serial("Disable\n");
        }

        SetUseSerialIO(value);
    }

    TRKReply(kReplyNoError);
    return kNoError;
}
