#!/bin/bash
# Static checks. Needs build/compile_commands.json: run `make compdb` first.

echo "== cppcheck"
cppcheck --check-level=exhaustive --project=build/compile_commands.json --enable=warning,style,performance,portability,information --platform=arm32-wchar_t4 --inline-suppr --suppressions-list=tools/suppressions.txt --include=tools/cppcheck-defines.h --checkers-report=tools/check_report.txt

# clangd --check exits 0 even when it finds problems, so look for its
# diagnostic lines ("E[...] [code] Line N: ...") instead. Other E[ lines
# are clangd testing its own refactorings, not problems in the code.
echo "== clangd"
clangd_issues=0
while IFS= read -r file; do
  diags=$(clangd --check="$file" 2>&1 | grep -E '^E\[[^]]*\] \[[^]]+\] Line [0-9]+:')
  if [ -n "$diags" ]; then
    echo "$file:"
    echo "$diags" | sed 's/^E\[[^]]*\] /  /'
    clangd_issues=$((clangd_issues + $(echo "$diags" | wc -l)))
  fi
done < <(find Src Inc nuse_config -name '*.[ch]' | sort)

echo "clangd: $clangd_issues issue(s)"
[ "$clangd_issues" -eq 0 ]
