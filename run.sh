clang main.c -o vm -framework Hypervisor
codesign --sign - --entitlements entitlements.plist --force vm
./vm
