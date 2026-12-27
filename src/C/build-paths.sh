#!/bin/bash
# Source from the C module directory. Explicit environment paths take priority.
a="${A_SRC:-}"
if [[ -z "$a" ]]; then
    for candidate in ../../PART_A/src ../A ../../PartA_4/PART_A/src ../../PartA_2/PART_A/src; do
        if [[ -f "$candidate/KitchenSession.cpp" ]]; then
            a="$candidate"
            break
        fi
    done
fi

b="${B_SRC:-../B}"
if [[ ! -f "$b/Recipe.cpp" && -z "${B_SRC:-}" ]]; then
    b="../联调依赖/src/B"
fi
