# The typefaces the theme embeds, fetched once into the build folder.
set(fonts_directory ${CMAKE_CURRENT_BINARY_DIR}/fonts)

set(
    fonts
    "Geist-SemiBold.ttf|https://raw.githubusercontent.com/vercel/geist-font/v1.9.2/fonts/Geist/ttf/Geist-SemiBold.ttf|b9f52322d6d20a7ff1e7fe1310ff12ec851aebb83d24f8b4f1d4149298f489b2"
    "GeistMono-Regular.ttf|https://raw.githubusercontent.com/vercel/geist-font/v1.9.2/fonts/GeistMono/ttf/GeistMono-Regular.ttf|5a0de4b3d54ab272f76a1d8c84b7fb24c67bbec6591d5300e61c7bc10094b6c8"
    "GoogleSans-SemiBold.ttf|https://fonts.gstatic.com/s/googlesans/v76/4Ua_rENHsxJlGDuGo1OIlJfC6l_24rlCK1Yo_Iqcsih3SAyH6cAwhX9RFD48TE63OOYKtrzaJ6li.ttf|421165bde8e945d07ef5b3ef4954f1bcc33e03a2bf7d07000b854554317cdf73"
    "GoogleSansCode-Regular.ttf|https://fonts.gstatic.com/s/googlesanscode/v22/pxihyogzv91QhV44Z_GQBHsGf5PuckJMZfIVTPZaiXEp_ht12EVEHsN1sCQNcmTVsw.ttf|3c84b7523b1a74cb9653e0b5d2b5b82fe60ba8bd6d1b92d236baa05d4a9f9081"
)

foreach(font IN LISTS fonts)
    string(REPLACE "|" ";" fields ${font})
    list(GET fields 0 name)
    list(GET fields 1 url)
    list(GET fields 2 hash)

    file(DOWNLOAD ${url} ${fonts_directory}/${name} EXPECTED_HASH SHA256=${hash})
endforeach()
