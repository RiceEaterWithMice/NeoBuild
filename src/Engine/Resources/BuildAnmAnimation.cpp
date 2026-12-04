/**
 * @file BuildAnmAnimation.cpp
 * @brief Reads frame data stored in BUILD ANM animation files.
 */
#include "BuildAnmAnimation.h"

#include <algorithm>
#include <limits>
#include <utility>

static constexpr std::size_t AnmHeaderSize = 128;
static constexpr std::size_t AnmCycleBlockSize = 128;
static constexpr std::size_t AnmPaletteOffset = AnmHeaderSize + AnmCycleBlockSize;
static constexpr std::size_t AnmPaletteEntrySize = 4;
static constexpr std::size_t AnmPaletteBytes = 256 * AnmPaletteEntrySize;
static constexpr std::size_t AnmDefaultPageOffset = 0x0b00;
static constexpr std::size_t AnmPageStride = 0x10000;
static constexpr std::size_t AnmPageHeaderSize = 8;
static constexpr std::size_t AnmDescriptorSize = 6;
static constexpr std::size_t AnmMaximumPages = 256;
static constexpr std::uint16_t AnmContinueFromPrevious = 0x8000u;
static constexpr std::uint16_t AnmContinueToNext = 0x4000u;
static constexpr std::uint16_t AnmRecordCountMask = 0x3fffu;

/**
 * @brief Sets the error to the value supplied by the caller.
 * @param error Receives a readable explanation if the operation fails.
 * @param message The message value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool SetError(std::string *error, const char *message)
{
    if (error) *error = message;
    return false;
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
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    Clear();
    const auto fail = [&](const char *message)
    {
        /**
         * @brief Handles clear for this part of NeoBuild.
         * @return The clear value.
         */
        Clear();
        return SetError(error, message);
    };

    constexpr std::size_t MaximumAnmFileSize = 64u * 1024u * 1024u;
    if (source.size() < AnmDefaultPageOffset ||
        /**
         * @brief Handles size for this part of NeoBuild.
         * @return The size value.
         */
        source.size() > MaximumAnmFileSize)
        return fail("ANM file is outside the supported 64 MiB size limit");

    if (source[0] != 'L' || source[1] != 'P' || source[2] != 'F' || source[3] != ' ')
        return fail("ANM file has an invalid LPF signature");
    if (source[16] != 'A' || source[17] != 'N' ||
        source[18] != 'I' || source[19] != 'M')
        return fail("ANM file has an invalid ANIM content signature");

    const std::uint16_t maximumPages = ReadU16(source.data() + 4);
    const std::uint16_t pageCount = ReadU16(source.data() + 6);
    const std::uint32_t recordCount = ReadU32(source.data() + 8);
    const std::uint16_t maximumRecordsPerPage = ReadU16(source.data() + 12);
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

    if (maximumPages == 0 || maximumPages > AnmMaximumPages ||
        pageCount == 0 || pageCount > maximumPages ||
        recordCount == 0 || recordCount > 65535u ||
        maximumPages != AnmMaximumPages ||
        maximumRecordsPerPage == 0 ||
        maximumRecordsPerPage > 256u ||
        descriptorOffset != AnmPaletteOffset + AnmPaletteBytes)
        return fail("ANM page table or record counts are outside supported limits");

    if (width != Width || height != Height || variant != 0 ||
        version > 1 || hasLastDelta > 1 || lastDeltaValid > 1 ||
        pixelType != 0 || compressionType != 1 ||
        otherRecordsPerFrame != 0 || bitmapType != 1)
        return fail("ANM format is not the supported 320x200, 256-colour RunSkipDump variant");

    if (frameCount != 0 && frameCount > recordCount)
        return fail("ANM frame count exceeds the available records");
    if (framesPerSecond == 0)
        return fail("ANM header does not provide a valid playback frame rate");

    const std::size_t descriptorBytes =
        AnmMaximumPages * AnmDescriptorSize;
    const std::size_t firstPageOffset =
        static_cast<std::size_t>(descriptorOffset) + descriptorBytes;
    if (firstPageOffset > source.size())
        return fail("ANM page table extends beyond the source file");

    /**
     * @brief Handles parsed frames for this part of NeoBuild.
     * @param recordCount The record count value used by this operation.
     * @return The parsed frames value.
     */
    std::vector<FrameRecord> parsedFrames(recordCount);
    /**
     * @brief Handles frame found for this part of NeoBuild.
     * @param recordCount The record count value used by this operation.
     * @param false The false value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    std::vector<bool> frameFound(recordCount, false);
    std::uint32_t previousBaseRecord = 0;
    std::uint16_t previousPageRecordCount = 0;
    bool previousContinuesToNext = false;

    for (std::size_t pageIndex = 0; pageIndex < pageCount; ++pageIndex)
    {
        const std::size_t descriptor = static_cast<std::size_t>(descriptorOffset) +
            pageIndex * AnmDescriptorSize;
        const std::uint16_t baseRecord = ReadU16(source.data() + descriptor);
        const std::uint16_t rawPageRecords = ReadU16(source.data() + descriptor + 2);
        const std::uint16_t pageBytes = ReadU16(source.data() + descriptor + 4);
        const std::uint16_t pageRecords = rawPageRecords & AnmRecordCountMask;
        const bool continuesFromPrevious =
            (rawPageRecords & AnmContinueFromPrevious) != 0;
        const bool continuesToNext = (rawPageRecords & AnmContinueToNext) != 0;

        if (pageRecords == 0 || pageRecords > maximumRecordsPerPage ||
            static_cast<std::uint64_t>(baseRecord) + pageRecords > recordCount)
            return fail("ANM page descriptor contains an invalid record range");

        if (pageIndex == 0)
        {
            if (continuesFromPrevious)
                return fail("The first ANM page cannot continue a record from a previous page");
        } else
        {
            if (continuesFromPrevious != previousContinuesToNext)
                return fail("ANM page continuation flags do not match");
            if (continuesFromPrevious &&
                static_cast<std::uint32_t>(baseRecord) !=
                    previousBaseRecord + previousPageRecordCount - 1u)
                return fail("ANM continued page does not begin with the previous page's last record");
        }
        if (pageIndex + 1u == pageCount && continuesToNext)
            return fail("The final ANM page cannot continue a record into a missing page");

        const std::uint64_t pageOffset64 = firstPageOffset +
            static_cast<std::uint64_t>(pageIndex) * AnmPageStride;
        if (pageOffset64 > source.size() ||
            /**
             * @brief Handles size for this part of NeoBuild.
             * @return The size value.
             */
            source.size() - static_cast<std::size_t>(pageOffset64) < AnmPageHeaderSize)
            return fail("ANM large page header is truncated");
        const std::size_t pageOffset = static_cast<std::size_t>(pageOffset64);

        // Each large page repeats its descriptor before the two-byte padding.
        // Check that copy against the table before trusting either structure.
        const std::uint16_t pageHeaderBase = ReadU16(source.data() + pageOffset);
        const std::uint16_t pageHeaderRecords = ReadU16(source.data() + pageOffset + 2u);
        const std::uint16_t pageHeaderBytes = ReadU16(source.data() + pageOffset + 4u);
        if (pageHeaderBase != baseRecord ||
            pageHeaderRecords != rawPageRecords ||
            pageHeaderBytes != pageBytes)
            return fail("ANM large-page header does not match its descriptor-table entry");

        const std::size_t offsetsBytes = static_cast<std::size_t>(pageRecords) * 2u;
        if (offsetsBytes + pageBytes > AnmPageStride - AnmPageHeaderSize)
            return fail("ANM large-page payload crosses its 64 KiB page boundary");

        const std::size_t pageContentOffset = pageOffset + AnmPageHeaderSize;
        if (offsetsBytes > source.size() - pageContentOffset ||
            /**
             * @brief Handles size for this part of NeoBuild.
             * @return The size value.
             */
            pageBytes > source.size() - pageContentOffset - offsetsBytes)
            return fail("ANM large-page contents are truncated");

        const std::size_t recordDataOffset = pageContentOffset + offsetsBytes;
        std::size_t accumulatedRecordBytes = 0;
        for (std::size_t recordIndex = 0; recordIndex < pageRecords; ++recordIndex)
        {
            const std::size_t recordLength = ReadU16(
                /**
                 * @brief Handles data for this part of NeoBuild.
                 * @return The data value.
                 */
                source.data() + pageContentOffset + recordIndex * 2u);
            if (recordLength > static_cast<std::size_t>(pageBytes) - accumulatedRecordBytes)
                return fail("ANM frame record length exceeds its page payload");

            const std::size_t frameIndex =
                static_cast<std::size_t>(baseRecord) + recordIndex;
            if (frameIndex >= parsedFrames.size())
                return fail("ANM frame record index is outside the animation");

            const bool isContinuedFirstRecord = recordIndex == 0 && continuesFromPrevious;
            if (isContinuedFirstRecord)
            {
                if (!frameFound[frameIndex])
                    return fail("ANM continued frame has no preceding page fragment");
            } else
            {
                if (frameFound[frameIndex])
                    return fail("ANM pages contain an overlapping frame record");
                frameFound[frameIndex] = true;
            }

            const std::size_t recordOffset = recordDataOffset + accumulatedRecordBytes;
            if (recordOffset > source.size() ||
                /**
                 * @brief Handles size for this part of NeoBuild.
                 * @return The size value.
                 */
                recordLength > source.size() - recordOffset)
                return fail("ANM frame record crosses the source file boundary");

            if (recordLength != 0)
            {
                std::vector<std::uint8_t> &record = parsedFrames[frameIndex].runSkipDump;
                if (recordLength > MaximumAnmFileSize - record.size())
                    return fail("ANM continued frame record exceeds the supported size limit");
                /**
                 * @brief Handles insert for this part of NeoBuild.
                 * @return The insert value.
                 */
                record.insert(record.end(),
                    /**
                     * @brief Handles begin for this part of NeoBuild.
                     * @return The begin value.
                     */
                    source.begin() + static_cast<std::ptrdiff_t>(recordOffset),
                    /**
                     * @brief Handles begin for this part of NeoBuild.
                     * @return The begin value.
                     */
                    source.begin() + static_cast<std::ptrdiff_t>(recordOffset + recordLength));
            }
            accumulatedRecordBytes += recordLength;
        }
        if (accumulatedRecordBytes != pageBytes)
            return fail("ANM frame lengths do not match the page descriptor byte count");

        previousBaseRecord = baseRecord;
        previousPageRecordCount = pageRecords;
        previousContinuesToNext = continuesToNext;
    }

    if (previousContinuesToNext)
        return fail("ANM animation ends with an incomplete continued frame");
    if (!std::all_of(frameFound.begin(), frameFound.end(),
                     [](bool found) { return found; }))
        return fail("ANM page table does not contain every animation frame");

    for (FrameRecord &frame : parsedFrames)
    {
        std::vector<std::uint8_t> &record = frame.runSkipDump;
        if (record.empty()) continue; // A zero-length record repeats the previous image.
        if (record.size() < 4u || record[0] != 0x42u)
            return fail("ANM frame record has an invalid or truncated four-byte header");

        std::size_t compressedOffset = 4u;
        if (record[1] != 0)
        {
            const std::size_t extraHeaderBytes = ReadU16(record.data() + 2);
            const std::size_t paddedExtraHeaderBytes =
                extraHeaderBytes + (extraHeaderBytes & 1u);
            if (paddedExtraHeaderBytes > record.size() - 4u)
                return fail("ANM continued frame header is truncated");
            compressedOffset += paddedExtraHeaderBytes;
        }
        if (compressedOffset > record.size())
            return fail("ANM frame header exceeds its record");
        /**
         * @brief Handles erase for this part of NeoBuild.
         * @return The erase value.
         */
        record.erase(record.begin(),
            /**
             * @brief Handles begin for this part of NeoBuild.
             * @return The begin value.
             */
            record.begin() + static_cast<std::ptrdiff_t>(compressedOffset));
    }

    // ANIMLIB skips this 128-byte block rather than applying its cycles.
    // Preserve the records for inspection, but keep the displayed palette fixed.
    std::array<BuildAnmPaletteCycle, PaletteCycleCount> parsedPaletteCycles{};
    for (std::size_t index = 0; index < PaletteCycleCount; ++index)
    {
        const std::size_t cycleOffset = AnmHeaderSize + index * 8u;
        BuildAnmPaletteCycle &cycle = parsedPaletteCycles[index];
        cycle.firstWord = ReadU16(source.data() + cycleOffset);
        cycle.rate = ReadU16(source.data() + cycleOffset + 2u);
        cycle.flags = ReadU16(source.data() + cycleOffset + 4u);
        cycle.low = source[cycleOffset + 6u];
        cycle.high = source[cycleOffset + 7u];
    }

    std::array<std::uint8_t, 768> parsedPalette{};
    for (std::size_t index = 0; index < 256; ++index)
    {
        const std::size_t sourceOffset = AnmPaletteOffset +
            index * AnmPaletteEntrySize;
        const std::size_t destinationOffset = index * 3u;
        // ANIMLIB uses B,G,R,pad entries and a six-bit display palette.
        parsedPalette[destinationOffset] =
            static_cast<std::uint8_t>(source[sourceOffset + 2u] >> 2);
        parsedPalette[destinationOffset + 1u] =
            static_cast<std::uint8_t>(source[sourceOffset + 1u] >> 2);
        parsedPalette[destinationOffset + 2u] =
            static_cast<std::uint8_t>(source[sourceOffset] >> 2);
    }

    // Keep the 64 KiB work buffer off the BuildEngine object and allocate it
    // only when an animation has passed validation.
    /**
     * @brief Handles assign for this part of NeoBuild.
     * @param ImageBufferSize The image buffer size value used by this operation.
     * @param u The u value used by this operation.
     * @return The assign value.
     */
    imageBuffer_.assign(ImageBufferSize, 0u);
    frames_ = std::move(parsedFrames);
    palette_ = parsedPalette;
    paletteCycles_ = parsedPaletteCycles;
    framesPerSecond_ = framesPerSecond;
    hasLastDelta_ = hasLastDelta != 0;
    lastDeltaValid_ = lastDeltaValid != 0;
    decodedFrame_ = -1;
    std::fill(imageBuffer_.begin(), imageBuffer_.end(), 0u);
    if (error) error->clear();
    return true;
}

void BuildAnmAnimation::Clear() noexcept
{
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    frames_.clear();
    /**
     * @brief Handles fill for this part of NeoBuild.
     * @return The fill value.
     */
    palette_.fill(0);
    /**
     * @brief Handles fill for this part of NeoBuild.
     * @return The fill value.
     */
    paletteCycles_.fill({});
    std::fill(imageBuffer_.begin(), imageBuffer_.end(), 0u);
    framesPerSecond_ = 0;
    hasLastDelta_ = false;
    lastDeltaValid_ = false;
    decodedFrame_ = -1;
}

bool BuildAnmAnimation::IsLoaded() const noexcept
{
    return !frames_.empty();
}

std::size_t BuildAnmAnimation::GetPlaybackFrameCount() const noexcept
{
    if (frames_.empty()) return 0;
    return HasValidLoopDelta() ? frames_.size() - 1u : frames_.size();
}

std::size_t BuildAnmAnimation::GetFrameCount() const noexcept
{
    return frames_.size();
}

std::uint16_t BuildAnmAnimation::GetFramesPerSecond() const noexcept
{
    return framesPerSecond_;
}

bool BuildAnmAnimation::HasValidLoopDelta() const noexcept
{
    return hasLastDelta_ && lastDeltaValid_ && frames_.size() > 1u;
}

/**
 * @brief Returns the current palette.
 * @return The get palette value.
 */
const std::array<std::uint8_t, 768> &BuildAnmAnimation::GetPalette() const noexcept
{
    return palette_;
}

const std::array<BuildAnmPaletteCycle, BuildAnmAnimation::PaletteCycleCount> &
BuildAnmAnimation::GetPaletteCycles() const noexcept
{
    return paletteCycles_;
}

bool BuildAnmAnimation::DecodeRunSkipDump(
    const std::vector<std::uint8_t> &source,
    std::vector<std::uint8_t> &destination,
    std::string *error)
{
    if (source.empty()) return true;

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
        if (sourceOffset >= source.size() || ++operationCount > 1000000u)
            return fail("ANM RunSkipDump stream is truncated or contains too many operations");

        const std::int8_t operation = ReadI8(source[sourceOffset++]);
        if (operation > 0)
        {
            const std::size_t count = static_cast<std::size_t>(operation);
            if (count > source.size() - sourceOffset ||
                /**
                 * @brief Handles size for this part of NeoBuild.
                 * @return The size value.
                 */
                count > destination.size() - destinationOffset)
                return fail("ANM short-dump operation exceeds input or image bounds");
            std::copy_n(source.data() + sourceOffset, count,
                /**
                 * @brief Handles begin for this part of NeoBuild.
                 * @return The begin value.
                 */
                destination.begin() + static_cast<std::ptrdiff_t>(destinationOffset));
            sourceOffset += count;
            destinationOffset += count;
            continue;
        }

        if (operation == 0)
        {
            if (source.size() - sourceOffset < 2u)
                return fail("ANM short-run operation is truncated");
            const std::uint8_t encodedCount = source[sourceOffset++];
            const std::size_t count = encodedCount == 0
                /**
                 * @brief Handles size for this part of NeoBuild.
                 * @return The size value.
                 */
                ? destination.size() : encodedCount;
            const std::uint8_t pixel = source[sourceOffset++];
            if (count > destination.size() - destinationOffset)
                return fail("ANM short-run operation exceeds image bounds");
            std::fill_n(destination.begin() + static_cast<std::ptrdiff_t>(destinationOffset),
                        count, pixel);
            destinationOffset += count;
            continue;
        }

        if (operation != std::numeric_limits<std::int8_t>::min())
        {
            const std::size_t count =
                static_cast<std::size_t>(static_cast<std::uint8_t>(operation) & 0x7fu);
            if (count > destination.size() - destinationOffset)
                return fail("ANM short-skip operation exceeds image bounds");
            destinationOffset += count;
            continue;
        }

        if (source.size() - sourceOffset < 2u)
            return fail("ANM long operation is missing its word count");
        const std::uint16_t encodedOperation = ReadU16(source.data() + sourceOffset);
        sourceOffset += 2u;
        if (encodedOperation == 0)
            return true;

        const std::uint16_t operationKind =
            static_cast<std::uint16_t>(encodedOperation >> 14u);
        const std::size_t count = encodedOperation & AnmRecordCountMask;

        if (operationKind <= 1u)
        {
            const std::size_t skipCount = encodedOperation;
            if (skipCount > destination.size() - destinationOffset)
                return fail("ANM long-skip operation exceeds image bounds");
            destinationOffset += skipCount;
            continue;
        }

        if (operationKind == 2u)
        {
            const std::size_t dumpCount = count == 0 ? destination.size() : count;
            if (dumpCount > source.size() - sourceOffset ||
                /**
                 * @brief Handles size for this part of NeoBuild.
                 * @return The size value.
                 */
                dumpCount > destination.size() - destinationOffset)
                return fail("ANM long-dump operation exceeds input or image bounds");
            std::copy_n(source.data() + sourceOffset, dumpCount,
                /**
                 * @brief Handles begin for this part of NeoBuild.
                 * @return The begin value.
                 */
                destination.begin() + static_cast<std::ptrdiff_t>(destinationOffset));
            sourceOffset += dumpCount;
            destinationOffset += dumpCount;
            continue;
        }

        if (sourceOffset >= source.size())
            return fail("ANM long-run operation is missing its pixel value");
        const std::uint8_t pixel = source[sourceOffset++];
        const std::size_t runCount = count == 0 ? destination.size() : count;
        if (runCount > destination.size() - destinationOffset)
            return fail("ANM long-run operation exceeds image bounds");
        std::fill_n(destination.begin() + static_cast<std::ptrdiff_t>(destinationOffset),
                    runCount, pixel);
        destinationOffset += runCount;
    }
}

bool BuildAnmAnimation::DecodeFrame(std::size_t frameIndex,
                                    std::vector<std::uint8_t> &pixels,
                                    std::string *error)
{
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    pixels.clear();
    if (!IsLoaded() || frameIndex >= frames_.size())
        return SetError(error, "ANM frame index is outside the loaded animation");

    if (static_cast<std::int64_t>(frameIndex) <= decodedFrame_)
    {
        std::fill(imageBuffer_.begin(), imageBuffer_.end(), 0u);
        decodedFrame_ = -1;
    }

    for (std::size_t index = static_cast<std::size_t>(decodedFrame_ + 1);
         index <= frameIndex; ++index)
    {
        if (!DecodeRunSkipDump(frames_[index].runSkipDump, imageBuffer_, error))
        {
            decodedFrame_ = -1;
            std::fill(imageBuffer_.begin(), imageBuffer_.end(), 0u);
            return false;
        }
        decodedFrame_ = static_cast<std::int64_t>(index);
    }

    /**
     * @brief Handles assign for this part of NeoBuild.
     * @return The assign value.
     */
    pixels.assign(imageBuffer_.begin(),
                  /**
                   * @brief Handles begin for this part of NeoBuild.
                   * @return The begin value.
                   */
                  imageBuffer_.begin() + static_cast<std::ptrdiff_t>(PixelCount));
    if (error) error->clear();
    return true;
}
