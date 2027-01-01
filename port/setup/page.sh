#!/bin/bash
# page.sh -- puts all that is given away of a version into one folder, with the text of a page for it: the version, sizes and checksums filled in
#
#     port/setup/page.sh        after make-setup.sh (all systems) and port/android/sign-apk.sh ... build/android/release/holmcross-kit.apk
#
# -> build/release: the four downloads of Setup, Holmcross-VERSION-android-arm64.apk, SHA256SUMS.txt and PAGE.md. It publishes nothing.
set -e
cd "$(dirname "$0")/../.."
version="$(sh port/package/version.sh)"
setup=build/port/setup; apk=build/android/release/holmcross-kit.apk; to=build/release
name="Holmcross-$version"; app="$name-android-arm64.apk"
files="$name-linux-x64.tar.gz $name-windows-x64.zip $name-macos-arm64.zip $name-macos-x64.zip"
for file in $files; do
    [ -e "$setup/$file" ] || { echo "page: $setup/$file is not there: make-setup.sh" >&2; exit 1; }
done
[ -e $apk ] || { echo "page: $apk is not there: make-apk.sh kit, then sign-apk.sh" >&2; exit 1; }
# an app of another version than the downloads is not what the page says
for list in linux/files android/assets; do
    grep -q "^version	$version\$" $setup/$list/parts.txt || { echo "page: $setup/$list is not of version $version" >&2; exit 1; }
done
rm -rf $to; mkdir -p $to
for file in $files; do
    cp $setup/$file $to/
done
cp $apk $to/$app
cd $to
sha256sum $files $app > SHA256SUMS.txt
sed -e '1,/-->/d' -e "s/@VERSION@/$version/g" -e '/^@SUMS@$/{r SHA256SUMS.txt
    d}' ../../port/setup/PAGE.md > PAGE.md
size() {
    sed -i "s/@SIZE $1@/$(stat -c %s "$2" | awk '{ printf "%.0f MB", $1 / 1000000 }')/" PAGE.md
}
size linux $name-linux-x64.tar.gz
size windows $name-windows-x64.zip
size mac $name-macos-arm64.zip
size mac-intel $name-macos-x64.zip
size android $app
if grep -n '@[A-Z]' PAGE.md; then
    echo "page: something was not filled in" >&2
    exit 1
fi
ls -l
sed -n '/^| for/,/^$/p; /^## Checksums/,$p' PAGE.md
