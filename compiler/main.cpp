// makocc OUT_DIR PROFILE|- FILE.c... -- CC1_ARGS... : compiles each file to OUT_DIR/<name>.o, on every core
#include <atomic>
#include <cstdio>
#include <filesystem>
#include <thread>
#include <vector>
#include "clang/CodeGen/CodeGenAction.h"
#include "clang/Frontend/CompilerInstance.h"
#include "clang/Frontend/CompilerInvocation.h"
#include "clang/Frontend/TextDiagnosticPrinter.h"
#include "llvm/Support/TargetSelect.h"
#include "llvm/Support/VirtualFileSystem.h"
extern "C" { void LLVMInitializeAArch64Target(); void LLVMInitializeAArch64TargetInfo(); void LLVMInitializeAArch64TargetMC(); void LLVMInitializeAArch64AsmPrinter(); void LLVMInitializeAArch64AsmParser(); }
static bool compile(const std::string& in, const std::string& out, std::vector<const char*> args) {
  std::vector<const char*> a = args;
  a.push_back("-o"); a.push_back(out.c_str()); a.push_back(in.c_str());
  auto inv = std::make_shared<clang::CompilerInvocation>();
  clang::DiagnosticOptions opts;
  clang::DiagnosticsEngine diags(llvm::makeIntrusiveRefCnt<clang::DiagnosticIDs>(), opts, new clang::TextDiagnosticPrinter(llvm::errs(), opts));
  if (!clang::CompilerInvocation::CreateFromArgs(*inv, a, diags)) return false;
  clang::CompilerInstance ci(inv);
  ci.setVirtualFileSystem(llvm::vfs::getRealFileSystem());
  ci.createDiagnostics();
  clang::EmitObjAction act;
  return ci.ExecuteAction(act);
}
int main(int argc, char** argv) {
  LLVMInitializeAArch64TargetInfo(); LLVMInitializeAArch64Target(); LLVMInitializeAArch64TargetMC(); LLVMInitializeAArch64AsmPrinter(); LLVMInitializeAArch64AsmParser();
  std::vector<std::string> files; int i = 2;
  for (; i < argc && std::string(argv[i]) != "--"; ++i) files.push_back(argv[i]);
  std::vector<const char*> args(argv + i + 1, argv + argc);
  // biggest first: the last one to finish is then a small one
  std::sort(files.begin(), files.end(), [](auto& a, auto& b) { return std::filesystem::file_size(a) > std::filesystem::file_size(b); });
  std::atomic<size_t> next{0}; std::atomic<int> failed{0};
  std::vector<std::thread> pool;
  for (unsigned t = 0; t < std::thread::hardware_concurrency(); ++t)
    pool.emplace_back([&] { for (size_t k; (k = next++) < files.size();)
      if (!compile(files[k], std::string(argv[1]) + "/" + std::filesystem::path(files[k]).stem().string() + ".o", args)) ++failed; });
  for (auto& t : pool) t.join();
  std::printf("%zu files, %d failed\n", files.size(), failed.load());
  return failed ? 1 : 0;
}
