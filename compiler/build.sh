# Trial, with Homebrew's LLVM on an ARM Mac: writes ./makocc. Figures: docs/portage-pc.md.
L=/opt/homebrew/opt/llvm
CL=$(ls $L/lib/libclang{Frontend,CodeGen,Driver,Parse,Sema,Serialization,Analysis,AnalysisLifetimeSafety,Edit,AST,ASTMatchers,Lex,Basic,Support,APINotes,Options}.a $L/lib/libclangScalable*.a 2>/dev/null)
LL=$($L/bin/llvm-config --link-static --libs aarch64 passes lto coverage frontenddriver frontendhlsl frontendopenmp frontendoffloading frontendopenacc irreader linker objcarcopts targetparser windowsdriver option abi)
$L/bin/clang++ -isysroot $(xcrun --show-sdk-path) -std=c++20 -O2 -I$L/include "$(dirname "$0")/main.cpp" -o makocc $CL $CL $LL -Wl,-dead_strip -L$L/lib -L/opt/homebrew/lib -lz -lzstd -lxml2 -lz3 2>&1 | grep -vE "warning|newer" | cut -c1-260 | head -${1:-30}
