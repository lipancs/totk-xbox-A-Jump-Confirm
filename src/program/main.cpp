#include <lib/diag/assert.hpp>
#include <lib/util/sys/mem_layout.hpp>

#include "xac/npad_hook.hpp"

extern "C" void exl_main(void* x0, void* x1) {
    (void)x0;
    (void)x1;

    const exl::util::ModuleInfo& main = exl::util::GetMainModuleInfo();
    xac::InstallNpadHooks(main.m_Total.m_Start, main.m_Total.m_Size);
}

extern "C" NORETURN void exl_exception_entry() {
    EXL_ABORT(0x420);
}
