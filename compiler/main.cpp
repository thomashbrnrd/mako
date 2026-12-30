// mako-cc FILES GAME OUTPUT: compiles a game's code, translated to C in the
// directory GAME (ppcrecomp emit), to the library OUTPUT that the engine loads
// (--code). FILES: the headers and sources that go with the engine, as build.sh
// gathers them. Writes "files done/files" as it goes. Nothing else is needed on
// the machine.
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <filesystem>
#include <string>
#include <thread>
#include <vector>

#include "clang/CodeGen/CodeGenAction.h"
#include "clang/Driver/CreateInvocationFromArgs.h"
#include "clang/Frontend/CompilerInstance.h"
#include "lld/Common/Driver.h"
#include "llvm/Support/TargetSelect.h"
#include "llvm/Support/VirtualFileSystem.h"

namespace fs = std::filesystem;

#ifdef __APPLE__
LLD_HAS_DRIVER(macho)
constexpr const char* kTarget = "arm64-apple-macos15.0";
constexpr const char* kProcessor = "-mcpu=apple-m1";
#elif defined(_WIN32)
LLD_HAS_DRIVER(coff)
constexpr const char* kTarget = "x86_64-pc-windows-msvc";
constexpr const char* kProcessor = "-march=x86-64-v3";
#else
LLD_HAS_DRIVER(elf)
constexpr const char* kTarget = "x86_64-unknown-linux-gnu";
constexpr const char* kProcessor = "-march=x86-64-v3";
#endif

static bool compile(const fs::path& files, const fs::path& game,
                    const std::string& source, const std::string& object) {
  const std::string headers = (files / "include").string(), own = game.string();
  std::vector<const char*> words = {"clang",
                                    "-target",
                                    kTarget,
                                    kProcessor,
                                    "-O3",
                                    "-w",
                                    "-DNDEBUG",
                                    "-nostdinc",
                                    "-isystem",
                                    headers.c_str(),
                                    "-I",
                                    own.c_str(),
#ifndef _WIN32
                                    "-fPIC",
                                    "-fvisibility=hidden",
#endif
                                    "-fno-math-errno",  // sqrt: an instruction
                                    "-fno-stack-protector",
                                    source.c_str()};
  clang::CreateInvocationOptions options;
  std::shared_ptr<clang::CompilerInvocation> invocation =
      clang::createInvocation(words, options);
  if (!invocation) return false;
  invocation->getFrontendOpts().OutputFile = object;
  clang::CompilerInstance compiler(invocation);
  compiler.setVirtualFileSystem(llvm::vfs::getRealFileSystem());
  compiler.createDiagnostics();
  clang::EmitObjAction action;
  return compiler.ExecuteAction(action);
}

static bool link(const fs::path& files, const std::vector<std::string>& objects,
                 const std::string& output) {
#ifdef __APPLE__
  const std::string system = (files / "libSystem.tbd").string();
  std::vector<const char*> words = {
      "ld64.lld",          "-dylib",      "-arch", "arm64",
      "-platform_version", "macos",       "15.0",  "15.0",
      "-install_name",     "@rpath/game", "-o",    output.c_str(),
      system.c_str()};
  const lld::DriverDef driver = {lld::Darwin, &lld::macho::link};
#elif defined(_WIN32)
  const std::string out = "/out:" + output;
  std::vector<const char*> words = {"lld-link",      "/dll",     "/noentry",
                                    "/nodefaultlib", "/opt:ref", "/noimplib",
                                    out.c_str()};
  const lld::DriverDef driver = {lld::WinLink, &lld::coff::link};
#else
  std::vector<const char*> words = {"ld.lld", "-shared", "-z",
                                    "defs",   "-o",      output.c_str()};
  const lld::DriverDef driver = {lld::Gnu, &lld::elf::link};
#endif
  for (const std::string& object : objects) words.push_back(object.c_str());
  return lld::lldMain(words, llvm::outs(), llvm::errs(), {driver}).retCode == 0;
}

int main(int argc, char** argv) {
  if (argc != 4) {
    std::fprintf(stderr, "usage: mako-cc FILES GAME OUTPUT\n");
    return 2;
  }
  llvm::InitializeNativeTarget();
  llvm::InitializeNativeTargetAsmPrinter();
  llvm::InitializeNativeTargetAsmParser();
  const fs::path files = argv[1], game = argv[2];
  const std::string output = argv[3];
  const fs::path objects_directory = output + ".objects";
  fs::create_directories(objects_directory);

  std::vector<fs::path> sources;
  for (const auto& entry : fs::directory_iterator(game))
    if (entry.path().extension() == ".c") sources.push_back(entry.path());
  // The longest first: no core is left alone with one at the end.
  std::sort(sources.begin(), sources.end(), [](const auto& a, const auto& b) {
    return fs::file_size(a) > fs::file_size(b);
  });
  sources.push_back(files / "game.c");
  sources.push_back(files / "estimates.cpp");

  std::vector<std::string> objects;
  for (const fs::path& source : sources)
    objects.push_back(
        (objects_directory / source.filename()).concat(".o").string());
  std::atomic<size_t> next = 0, ended = 0;
  std::atomic<bool> failed = false;
  const char* wanted = std::getenv("TRY_THREADS");
  const unsigned count = wanted ? unsigned(std::atoi(wanted)) : std::max(1u, std::thread::hardware_concurrency());
  std::vector<std::thread> workers;
  for (unsigned i = 0; i < count;
       ++i)
    workers.emplace_back([&] {
      for (size_t n; !failed && (n = next++) < sources.size();)
        if (compile(files, game, sources[n].string(), objects[n])) {
          std::printf("%zu/%zu\n", ++ended, sources.size());
          std::fflush(stdout);  // read by the launcher, which shows it
        } else {
          failed = true;
        }
    });
  for (std::thread& worker : workers) worker.join();
  const bool done = !failed && link(files, objects, output);
  fs::remove_all(objects_directory);
  return done ? 0 : 1;
}
