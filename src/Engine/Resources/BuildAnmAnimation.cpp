#include "BuildAnmAnimation.h"

#include <algorithm>
#include <limits>

namespace
{
constexpr std::size_t AnmHeaderSize = 128;
constexpr std::size_t AnmReservedSize = 128;
constexpr std::size_t AnmPaletteOffset = AnmHeaderSize + AnmReservedSize;
constexpr std::size_t AnmPaletteEntrySize = 4;
constexpr std::size_t AnmPaletteBytes = 256 * AnmPaletteEntrySize;
constexpr std::size_t AnmDescriptorSize = 6;
constexpr std::size_t AnmDescriptorCount = 256;
constexpr std::size_t AnmDefaultPageOffset = 0x0b00;
constexpr std::size_t AnmPageStride = 0x10000;
constexpr std::size_t AnmPageHeaderSize = 8;
constexpr std::uint16_t AnmContinueFromPrevious = 0x8000u;
constexpr std::uint16_t AnmContinueToNext = 0x4000u;
constexpr std::uint16_t AnmRecordCountMask = 0x3fffu;

bool SetError(std::string *error, const char *message)
{
    if (error) *error = message;
    return false;
}
}

std::uint16_t BuildAnmAnimation::ReadU16(const std::uint8_t *bytes) noexcept
{
    return static_cast<std::uint16_t>(bytes[0]) |
        static_cast<std::uint16_t>(static_cast<std::uint16_t>(bytes[1]) << 8);
}

std::uint32_t BuildAnmAnimation::ReadU32(const std::uint8_t *bytes) noexcept
{
    return static_cast<std::uint32_t>(bytes[0]) |
        (static_cast<std::uint32_t>(bytes[1]) << 8) |
        (static_cast<std::uint32_t>(bytes[2]) << 16) |
        (static_cast<std::uint32_t>(bytes[3]) << 24);
}

std::int8_t BuildAnmAnimation::ReadI8(std::uint8_t value) noexcept
{
    const int signedValue = value <= 127u ? static_cast<int>(value) :
        static_cast<int>(value) - 256;
    return static_cast<std::int8_t>(signedValue);
}

bool BuildAnmAnimation::Load(const std::vector<std::uint8_t> &source,
                             std::string *error)
{
    Clear();
    const auto fail = [&](const char *message)
    {
        Clear();
        return SetError(error, message);
    };

    constexpr std::size_t MaximumAnmFileSize = 16u * 1024u * 1024u;
    if (source.size() < AnmDefaultPageOffset ||
        source.size() > MaximumAnmFileSize)
        return fail("ANM file is outside the supported 16 MiB size limit");

    if (source[0] != 'L' || source[1] != 'P' || source[2] != 'F' || source[3] != ' ')
        return fail("ANM file has an invalid LPF signature");
    if (source[16] != 'A' || source[17] != 'N' ||
        source[18] != 'I' || source[19] != 'M')
        return fail("ANM file has an invalid ANIM content signature");

    const std::uint16_t maxPages = ReadU16(source.data() + 4);
    const std::uint16_t pageCount = ReadU16(source.data() + 6);
    const std::uint32_t recordCount = ReadU32(source.data() + 8);
    const std::uint16_t maxRecordsPerPage = ReadU16(source.data() + 12);
    const std::uint16_t descriptorOffset = ReadU16(source.data() + 14);
    const std::uint16_t width = ReadU16(source.data() + 20);
    const std::uint16_t height = ReadU16(source.data() + 22);
    const std::uint8_t variant = source[24];
    const std::uint8_t version = source[25];
    const std::uint8_t hasLastDelta = source[26];
    const std::uint8_t lastDeltaValid = source[27];
    const std::uint8_t pixelType = source[28];
    const std::uint8_t compressionType = source[29];
    const std::uint8_t otherRecordsPerFrame = source[30];
    const std::uint8_t bitmapType = source[31];
    const std::uint32_t frameCount = ReadU32(source.data() + 64);
    const std::uint16_t framesPerSecond = ReadU16(source.data() + 68);

    if (maxPages == 0 || maxPages > AnmDescriptorCount ||
        pageCount == 0 || pageCount > maxPages ||
        recordCount == 0 || recordCount > 65534u ||
        maxRecordsPerPage == 0 ||
        descriptorOffset < AnmPaletteOffset + AnmPaletteBytes ||
        static_cast<std::uint64_t>(descriptorOffset) +
            AnmDescriptorCount * AnmDescriptorSize > source.size())
        return fail("ANM page table or record counts are outside supported limits");

    if (width != Width || height != Height || variant != 0 ||
        version > 1 || hasLastDelta > 1 || lastDeltaValid > 1 ||
        pixelType != 0 || compressionType != 1 ||
        otherRecordsPerFrame != 0 || bitmapType != 1)
        return fail("ANM format is not the supported 320x200, 256-colour RunSkipDump variant");

    if (frameCount != 0 && frameCount > recordCount)
        return fail("ANM frame count exceeds the available records");

    const std::size_t pageTableBytes = AnmDescriptorCount * AnmDescriptorSize;
    const std::size_t pageTableEnd = static_cast<std::size_t>(descriptorOffset) +
        pageTableBytes;
    if (pageTableEnd > source.size() || pageTableEnd > AnmDefaultPageOffset)
        return fail("ANM large-page descriptor table overlaps page data or exceeds the file");

    // The original ANIMLIB API exposes nRecords as its frame count. nFrames is advisory metadata.
    const std::size_t actualFrames = recordCount;
    std::vector<FrameRecord> parsedFrames(actualFrames);
    std::vector<bool> frameFound(actualFrames, false);

    for (std::size_t pageIndex = 0; pageIndex < pageCount; ++pageIndex)
    {
        const std::size_t descriptor = static_cast<std::size_t>(descriptorOffset) +
            pageIndex * AnmDescriptorSize;
        const std::uint16_t baseRecord = ReadU16(source.data() + descriptor);
        const std::uint16_t rawPageRecords = ReadU16(source.data() + descriptor + 2);
        const std::uint16_t descriptorBytes = ReadU16(source.data() + descriptor + 4);
        const std::uint16_t pageRecords = rawPageRecords & AnmRecordCountMask;
        const bool continuesFromPrevious =
            (rawPageRecords & AnmContinueFromPrevious) != 0;
        const bool continuesToNext = (rawPageRecords & AnmContinueToNext) != 0;

        if (pageRecords == 0 || pageRecords > maxRecordsPerPage ||
            static_cast<std::uint64_t>(baseRecord) + pageRecords > recordCount)
            return fail("ANM page descriptor contains an invalid record range");

        const std::uint64_t pageOffset64 = AnmDefaultPageOffset +
            static_cast<std::uint64_t>(pageIndex) * AnmPageStride;
        if (pageOffset64 > source.size() ||
            source.size() - static_cast<std::size_t>(pageOffset64) <
                AnmPageHeaderSize)
            return fail("ANM large page header is truncated");
        const std::size_t pageOffset = static_cast<std::size_t>(pageOffset64);

        const std::uint16_t pageBase = ReadU16(source.data() + pageOffset);
        const std::uint16_t rawHeaderRecords =
            ReadU16(source.data() + pageOffset + 2);
        const std::uint16_t pageBytes = ReadU16(source.data() + pageOffset + 4);
        const std::uint16_t headerRecords = rawHeaderRecords & AnmRecordCountMask;
        if (pageBase != baseRecord || headerRecords != pageRecords ||
            pageBytes != descriptorBytes ||
            (((rawHeaderRecords & AnmContinueFromPrevious) != 0) != continuesFromPrevious) ||
            (((rawHeaderRecords & AnmContinueToNext) != 0) != continuesToNext))
            return fail("ANM page header does not match its descriptor table entry");

        const std::size_t offsetsBytes = static_cast<std::size_t>(pageRecords) * 2u;
        if (offsetsBytes + descriptorBytes > AnmPageStride - AnmPageHeaderSize)
            return fail("ANM large-page payload crosses its 64 KiB page boundary");
        const std::size_t pageContentOffset = pageOffset + AnmPageHeaderSize;
        if (offsetsBytes > source.size() - pageContentOffset ||
            descriptorBytes > source.size() - pageContentOffset - offsetsBytes)
            return fail("ANM large-page contents are truncated");

        const std::size_t recordDataOffset = pageContentOffset + offsetsBytes;
        const std::size_t recordDataEnd = recordDataOffset + descriptorBytes;
        if (recordDataEnd > pageOffset + AnmPageStride)
            return fail("ANM large-page payload overlaps the next page");
        std::size_t accumulatedRecordBytes = 0;
        for (std::size_t recordIndex = 0; recordIndex < pageRecords; ++recordIndex)
        {
            const std::size_t recordLength = ReadU16(
                source.data() + pageContentOffset + recordIndex * 2u);
            if (recordLength < 4u ||
                recordLength > descriptorBytes - accumulatedRecordBytes)
                return fail("ANM frame record length is invalid");

            const std::size_t frameIndex =
                static_cast<std::size_t>(baseRecord) + recordIndex;
            if (frameIndex >= actualFrames || frameFound[frameIndex])
                return fail("ANM pages contain overlapping or out-of-range frame records");

            const std::size_t recordOffset = recordDataOffset + accumulatedRecordBytes;
            if (recordOffset > recordDataEnd ||
                recordLength > recordDataEnd - recordOffset)
                return fail("ANM frame record crosses its large-page boundary");

            const std::uint8_t *record = source.data() + recordOffset;
            std::size_t compressedOffset = 4u;
            if (record[1] != 0)
            {
                const std::size_t continuedBytes = ReadU16(record + 2);
                const std::size_t skipBytes = 4u + continuedBytes + (continuedBytes & 1u);
                if (skipBytes > recordLength)
                    return fail("ANM continued frame record is truncated");
                compressedOffset = skipBytes;
            }
            if (compressedOffset >= recordLength)
                return fail("ANM frame record has no RunSkipDump payload");

            parsedFrames[frameIndex].offset = recordOffset + compressedOffset;
            parsedFrames[frameIndex].size = recordLength - compressedOffset;
            frameFound[frameIndex] = true;
            accumulatedRecordBytes += recordLength;
        }
        if (accumulatedRecordBytes > descriptorBytes)
            return fail("ANM frame records exceed the page payload byte count");
    }

    if (!std::all_of(frameFound.begin(), frameFound.end(),
                     [](bool found) { return found; }))
        return fail("ANM page table does not contain every animation frame");

    for (std::size_t index = 0; index < 256; ++index)
    {
        const std::size_t sourceOffset = AnmPaletteOffset +
            index * AnmPaletteEntrySize;
        const std::size_t destinationOffset = index * 3u;
        // ANIMLIB exposes RGB values, then MENUES.C shifts each channel to
        // the six-bit palette range used by the original video hardware.
        palette_[destinationOffset] = static_cast<std::uint8_t>(
            source[sourceOffset + 2u] >> 2);
        palette_[destinationOffset + 1u] = static_cast<std::uint8_t>(
            source[sourceOffset + 1u] >> 2);
        palette_[destinationOffset + 2u] = static_cast<std::uint8_t>(
            source[sourceOffset] >> 2);
    }

    source_ = source;
    frames_ = std::move(parsedFrames);
    framesPerSecond_ = framesPerSecond != 0 ? framesPerSecond :
        static_cast<std::uint16_t>(version == 0 ? 18 : 70);
    decodedFrame_ = -1;
    imageBuffer_.fill(0);
    if (error) error->clear();
    return true;
}

void BuildAnmAnimation::Clear() noexcept
{
    source_.clear();
    frames_.clear();
    palette_.fill(0);
    imageBuffer_.fill(0);
    framesPerSecond_ = 0;
    decodedFrame_ = -1;
}

bool BuildAnmAnimation::IsLoaded() const noexcept
{
    return !source_.empty() && !frames_.empty();
}

std::size_t BuildAnmAnimation::GetPlaybackFrameCount() const noexcept
{
    return frames_.empty() ? 0 : frames_.size() - 1;
}

std::size_t BuildAnmAnimation::GetFrameCount() const noexcept
{
    return frames_.size();
}

std::uint16_t BuildAnmAnimation::GetFramesPerSecond() const noexcept
{
    return framesPerSecond_;
}

const std::array<std::uint8_t, 768> &BuildAnmAnimation::GetPalette() const noexcept
{
    return palette_;
}

bool BuildAnmAnimation::DecodeRunSkipDump(
    const std::uint8_t *source, std::size_t sourceSize,
    std::array<std::uint8_t, ImageBufferSize> &destination,
    std::string *error)
{
    if (!source || sourceSize == 0)
        return SetError(error, "ANM frame has an empty RunSkipDump stream");

    std::size_t sourceOffset = 0;
    std::size_t destinationOffset = 0;
    std::size_t operationCount = 0;
    const auto fail = [error](const char *message)
    {
        if (error) *error = message;
        return false;
    };

    for (;;)
    {
        if (sourceOffset >= sourceSize || ++operationCount > 1000000u)
            return fail("ANM RunSkipDump stream is truncated or contains too many operations");

        const std::int8_t operation = ReadI8(source[sourceOffset++]);
        if (operation > 0)
        {
            const std::size_t count = static_cast<std::size_t>(operation);
            if (count > sourceSize - sourceOffset ||
                count > destination.size() - destinationOffset)
                return fail("ANM short-dump operation exceeds input or image bounds");
            std::copy_n(source + sourceOffset, count,
                        destination.begin() + static_cast<std::ptrdiff_t>(destinationOffset));
            sourceOffset += count;
            destinationOffset += count;
            continue;
        }

        if (operation == 0)
        {
            if (sourceSize - sourceOffset < 2u)
                return fail("ANM short-run operation is truncated");
            const std::uint8_t encodedCount = source[sourceOffset++];
            const std::uint8_t pixel = source[sourceOffset++];
            const std::size_t count = encodedCount == 0 ? ImageBufferSize : encodedCount;
            if (count > destination.size() - destinationOffset)
                return fail("ANM short-run operation exceeds image bounds");
            std::fill_n(destination.begin() + static_cast<std::ptrdiff_t>(destinationOffset),
                        count, pixel);
            destinationOffset += count;
            continue;
        }

        const int shortSkip = static_cast<int>(operation) + 128;
        if (shortSkip != 0)
        {
            const std::size_t count = static_cast<std::size_t>(shortSkip);
            if (count > destination.size() - destinationOffset)
                return fail("ANM short-skip operation exceeds image bounds");
            destinationOffset += count;
            continue;
        }

        if (sourceSize - sourceOffset < 2u)
            return fail("ANM long operation is missing its word count");
        const std::uint16_t encodedCount = ReadU16(source + sourceOffset);
        sourceOffset += 2u;
        if (encodedCount == 0)
            return true;

        if (encodedCount < 0x8000u)
        {
            const std::size_t count = encodedCount;
            if (count > destination.size() - destinationOffset)
                return fail("ANM long-skip operation exceeds image bounds");
            destinationOffset += count;
            continue;
        }

        const std::size_t count = encodedCount - 0x8000u;
        if (count >= 0x4000u)
        {
            if (sourceOffset >= sourceSize)
                return fail("ANM long-run operation is missing its pixel value");
            const std::uint8_t pixel = source[sourceOffset++];
            const std::size_t runLength = count == 0x4000u
                ? ImageBufferSize : count - 0x4000u;
            if (runLength > destination.size() - destinationOffset)
                return fail("ANM long-run operation exceeds image bounds");
            std::fill_n(destination.begin() + static_cast<std::ptrdiff_t>(destinationOffset),
                        runLength, pixel);
            destinationOffset += runLength;
            continue;
        }

        const std::size_t dumpLength = count == 0 ? ImageBufferSize : count;
        if (dumpLength > sourceSize - sourceOffset ||
            dumpLength > destination.size() - destinationOffset)
            return fail("ANM long-dump operation exceeds input or image bounds");
        std::copy_n(source + sourceOffset, dumpLength,
                    destination.begin() + static_cast<std::ptrdiff_t>(destinationOffset));
        sourceOffset += dumpLength;
        destinationOffset += dumpLength;
    }
}

bool BuildAnmAnimation::DecodeFrame(std::size_t frameIndex,
                                    std::vector<std::uint8_t> &pixels,
                                    std::string *error)
{
    pixels.clear();
    if (!IsLoaded() || frameIndex >= frames_.size())
        return SetError(error, "ANM frame index is outside the loaded animation");

    if (static_cast<std::int64_t>(frameIndex) <= decodedFrame_)
    {
        imageBuffer_.fill(0);
        decodedFrame_ = -1;
    }

    for (std::size_t index = static_cast<std::size_t>(decodedFrame_ + 1);
         index <= frameIndex; ++index)
    {
        const FrameRecord &frame = frames_[index];
        if (frame.offset > source_.size() ||
            frame.size > source_.size() - frame.offset)
            return SetError(error, "ANM frame payload is outside the source file");
        if (!DecodeRunSkipDump(source_.data() + frame.offset, frame.size,
                               imageBuffer_, error))
        {
            decodedFrame_ = -1;
            imageBuffer_.fill(0);
            return false;
        }
        decodedFrame_ = static_cast<std::int64_t>(index);
    }

    pixels.assign(imageBuffer_.begin(),
                  imageBuffer_.begin() + static_cast<std::ptrdiff_t>(PixelCount));
    if (error) error->clear();
    return true;
}
