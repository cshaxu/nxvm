# Publish raw exchanges only through KVM's typed frame providers.
# Importing the policy does not grant any consumer access.
include_guard()
list(APPEND lib_restricted_symbols kvm_base_frame_exchange_publish)
list(APPEND lib_provider_exclusions "KVM_|kvm_")
