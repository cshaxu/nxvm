# Shared KVM tests

Copy src/lib, src/kvm, test/lib and test/kvm together. The suite uses
the Lib registration and boundary tools, lifetime fault injection and
the Broker display probe. Only the integration driver consumes the
Broker probe interface. White-box access stays in the owning package.

```text
cmake -G Ninja -S test/kvm -B build/kvm-tests -DCMAKE_BUILD_TYPE=Release
cmake --build build/kvm-tests --target shared-kvm-tests
ctest --test-dir build/kvm-tests --output-on-failure
```

| Owner | Common coverage | Platform coverage |
| --- | --- | --- |
| KVM Base | Mailbox, key lifetime, matching, input delivery and text contracts | No platform implementation directories or artificial platform tests. |
| KVM Console | Frame/input contracts and failure output | Windows has an actual worker with retirement/keyboard/shutdown tests; Linux component tests public acquisition failure, null result and safe repeated create/destroy. |
| KVM Window | Geometry, frame/motion/damage and failure output | Windows has native capture/message/keyboard tests; Linux component tests public acquisition rejection and safe repeated create/destroy. |

The desktop label includes tests that create hidden native windows.
Reserve an interactive desktop for full coverage. The background subset
excludes those cases.

## Independent front end

The Win32 GNU Ninja desktop test `kvm.integration/kvm_frontend`
builds KVM with just Lib Types, Base, Console and Console Broker in a fresh
tree. The link map must show actual archive members. The executable exercises
Raw Console, Window, publisher replacement, input, acknowledgements and
retirement without a monitor or machine.
