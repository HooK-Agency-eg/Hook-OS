#!/bin/sh
# بناء محلي على أي جهاز دبيان/أوبونتو (محتاج روت + ~15 جيجا مساحة)
set -e
cd "$(dirname "$0")/../live-build"
./auto/config
sudo ./auto/build
ls -la ./*.iso
sha256sum ./*.iso
