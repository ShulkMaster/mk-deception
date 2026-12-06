extern "C" void __destroy_global_chain(void);

__declspec(section ".dtors") extern void* const __destroy_global_chain_reference = __destroy_global_chain;
