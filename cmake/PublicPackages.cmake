# Composition order belongs to the consuming repository.
set(repository_ab lib kvm emulator x86-debug ibmpc-product)
set(repository_cd ibmpc-hardware ibmpc-machine x86-core-base x86-core-soft x86-core-whp)
set(repository_packages ${repository_ab} ${repository_cd})
