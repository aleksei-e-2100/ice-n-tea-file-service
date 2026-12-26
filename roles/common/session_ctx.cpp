/**
 * @file session_ctx.cpp
 * @brief Session context for the file transfer channel
 */

#include "session_ctx.h"

#include <cstring>

#include "crypto.h"

Frame::Frame(size_t bufLen)
{
    buf.resize(bufLen);
    len = bufLen;
    offset = 0;
}

void SessionCtx::init(bool isInitiator)
{
    inNonce_.resize(Crypto::nonceLen);
    std::memset(inNonce_.data(), 0, inNonce_.size());

    outNonce_.resize(Crypto::nonceLen);
    std::memset(outNonce_.data(), 0, outNonce_.size());

    // Partition the nonce space based on handshake initiator (most significant byte in little-endian):
    // Client -> Server: most significant byte 0x00
    // Server -> Client: most significant byte 0x80

    if (isInitiator)
        inNonce_.back() = 0x80;
    else
        outNonce_.back() = 0x80;
}

const FastVecUchar& SessionCtx::inNonce()
{
    incNonce(inNonce_);
    return inNonce_;
}

const FastVecUchar& SessionCtx::outNonce()
{
    incNonce(outNonce_);
    return outNonce_;
}

void SessionCtx::resizeInBufForNextBlock()
{
    size_t restLen = fSize - fSizeDone;
    size_t nextBlockLen = (restLen > maxBlockLen) ? maxBlockLen : restLen;
    size_t requiredBufLen = nextBlockLen + sizeof(BlockSuffix);

    if (inBuf.size() != requiredBufLen)
        inBuf.resize(requiredBufLen);
}

void SessionCtx::incNonce(FastVecUchar& nonce)
{
    // Increment the lower (nonce length - 1) bytes,
    // leaving the direction (most significant byte) byte untouched
    const size_t counterLen = nonce.size() - 1;

    for (size_t byte = 0; byte < counterLen; ++byte)
    {
        if (nonce[byte] == 0xFF)
        {
            nonce[byte] = 0;
        }
        else
        {
            ++nonce[byte];
            return;
        }
    }

    // If the loop finishes, it means all counter bytes (nonce.size() - 1) consisted of 0xFF
    // and wrapped around to 0 (this poses a risk to encryption, but will never happen in practice
    // given the immense length of the 88-bit counter)
}
