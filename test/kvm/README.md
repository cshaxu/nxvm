# Shared KVM tests

Copy src/lib, src/kvm, test/lib and test/kvm together. The suite uses
the Lib registration and boundary tools and lifetime fault injection.
White-box access stays in the owning package.

```text
cmake -G Ninja -S test/kvm -B build/kvm-tests -DCMAKE_BUILD_TYPE=Release
cmake --build build/kvm-tests --target shared-kvm-tests
ctest --test-dir build/kvm-tests --output-on-failure
```

| Owner | Common coverage | Platform coverage |
| --- | --- | --- |
| KVM Base | Mailbox, key lifetime, matching, input delivery, frame storage and copy | No platform implementation directories or artificial platform tests. |
| KVM Console | Text output, input binding and failure output | Worker retirement, keyboard, shutdown and unavailable worker tests use Lib Base. |
| KVM Window | Geometry, frame/motion/damage and delivered input | Lib fixtures drive capture, messages, keyboard and acquisition failure. Lib Window checks native message translation. |
| KVM Session | Display selection, hotkey dispatch, viewport forwarding and leaf lifetime | Leaf substitutes require no desktop. |

Shared units do not open native windows or activate native consoles.
An external desktop driver can exercise the Window retirement fixture
through its test interface. Even a hidden native window requires that driver.

The main build checks direct and exported links against the KVM provider
set.
