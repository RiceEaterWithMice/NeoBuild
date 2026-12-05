function(build_engine_prepare_imslug_imgui_adapter output_path source_path)
    file(READ "${source_path}" adapter_source)
    string(REPLACE "\r\n" "\n" adapter_source "${adapter_source}")

    set(old_contains [=[
        static bool SlugFontSrcContainsGlyph(ImFontAtlas* atlas, ImFontConfig* src, ImWchar codepoint)
        {
            IM_UNUSED(atlas);
            SlugFontSource* source = (SlugFontSource*)src->FontLoaderData;
            if (source == nullptr || source->Magic != kSourceMagic || source->Font == nullptr)
                return false;
            if (ImSlugGetGlyphIndex(source->Font, (unsigned int)codepoint) != 0)
                return true;
            // We can render the ellipsis from its dots (no bitmap), so claim the
            // ellipsis codepoints whenever the source has a dot glyph. This keeps
            // ImFont::EllipsisAutoBake false, so ImGui's texture-compositing
            // ellipsis path (which needs a packed '.' rect) never runs for us.
            return IsEllipsisCodepoint(codepoint) && source->DotGlyphIndex != 0;
        }
]=])
    set(new_contains [=[
        static constexpr int kSyntheticEllipsisGlyphIndex = -1;

        static int SlugFontSrcGetGlyphIndexFromCodepoint(ImFontAtlas* atlas, ImFontConfig* src, ImWchar codepoint)
        {
            IM_UNUSED(atlas);
            SlugFontSource* source = (SlugFontSource*)src->FontLoaderData;
            if (source == nullptr || source->Magic != kSourceMagic || source->Font == nullptr)
                return 0;

            const int glyphIndex = (int)ImSlugGetGlyphIndex(source->Font, (unsigned int)codepoint);
            if (glyphIndex != 0)
                return glyphIndex;

            return IsEllipsisCodepoint(codepoint) && source->DotGlyphIndex != 0
                ? kSyntheticEllipsisGlyphIndex : 0;
        }

        static bool SlugFontSrcContainsGlyph(ImFontAtlas* atlas, ImFontConfig* src, int glyphIndex)
        {
            IM_UNUSED(atlas);
            IM_UNUSED(src);
            return glyphIndex != 0;
        }
]=])
    string(FIND "${adapter_source}" "${old_contains}" contains_position)
    if(contains_position EQUAL -1)
        message(FATAL_ERROR "The local imslug adapter no longer matches the Dear ImGui 1.93 compatibility patch")
    endif()
    string(REPLACE "${old_contains}" "${new_contains}" adapter_source "${adapter_source}")

    set(old_baked [=[
        static bool SlugFontBakedLoadGlyph(ImFontAtlas* atlas, ImFontConfig* src, ImFontBaked* baked, void* loaderData,
                                           ImWchar codepoint, ImFontGlyph* outGlyph, float* outAdvanceX)
        {
            IM_UNUSED(atlas);
            IM_UNUSED(src);
            SlugBakedSrc* bakedSrc = (SlugBakedSrc*)loaderData;
            if (bakedSrc == nullptr || bakedSrc->Source == nullptr)
                return false;
            ImSlugFont* font = bakedSrc->Source->Font;

            const int glyphIndex = ImSlugGetGlyphIndex(font, (unsigned int)codepoint);
            const bool synthetic =
                (glyphIndex == 0) && IsEllipsisCodepoint(codepoint) && bakedSrc->Source->DotGlyphIndex != 0;
            if (glyphIndex == 0 && !synthetic)
                return false;
]=])
    set(new_baked [=[
        static bool SlugFontBakedLoadGlyph(ImFontAtlas* atlas, ImFontConfig* src, ImFontBaked* baked, void* loaderData,
                                           int glyphIndex, ImFontGlyph* outGlyph, float* outAdvanceX)
        {
            IM_UNUSED(atlas);
            IM_UNUSED(src);
            SlugBakedSrc* bakedSrc = (SlugBakedSrc*)loaderData;
            if (bakedSrc == nullptr || bakedSrc->Source == nullptr)
                return false;
            ImSlugFont* font = bakedSrc->Source->Font;

            const bool synthetic = glyphIndex == kSyntheticEllipsisGlyphIndex;
            if (glyphIndex == 0 || (glyphIndex < 0 && !synthetic))
                return false;
            const ImWchar codepoint = outGlyph ? outGlyph->Codepoint : 0;
]=])
    string(FIND "${adapter_source}" "${old_baked}" baked_position)
    if(baked_position EQUAL -1)
        message(FATAL_ERROR "The local imslug glyph loader no longer matches the Dear ImGui 1.93 compatibility patch")
    endif()
    string(REPLACE "${old_baked}" "${new_baked}" adapter_source "${adapter_source}")

    set(old_registration [=[
                loader.FontSrcInit = SlugFontSrcInit;
                loader.FontSrcDestroy = SlugFontSrcDestroy;
                loader.FontSrcContainsGlyph = SlugFontSrcContainsGlyph;
]=])
    set(new_registration [=[
                loader.FontSrcInit = SlugFontSrcInit;
                loader.FontSrcDestroy = SlugFontSrcDestroy;
                loader.FontSrcGetGlyphIndexFromCodepoint = SlugFontSrcGetGlyphIndexFromCodepoint;
                loader.FontSrcContainsGlyph = SlugFontSrcContainsGlyph;
]=])
    string(FIND "${adapter_source}" "${old_registration}" registration_position)
    if(registration_position EQUAL -1)
        message(FATAL_ERROR "The local imslug font loader registration no longer matches the Dear ImGui 1.93 compatibility patch")
    endif()
    string(REPLACE "${old_registration}" "${new_registration}" adapter_source "${adapter_source}")

    string(REPLACE "verified against Dear ImGui v1.92.9b:" "adapted for Dear ImGui v1.93.1's glyph-index callbacks:" adapter_source "${adapter_source}")
    string(REPLACE "the pinned v1.92.9b RenderText/RenderChar" "Dear ImGui 1.93.1 RenderText/RenderChar" adapter_source "${adapter_source}")

    file(WRITE "${output_path}" "${adapter_source}")
endfunction()
