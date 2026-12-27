# 経路・部分木への作用と順序付き積、値域・絶対偏差和を愚直解と比較
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -Iac-library -fsanitize=address,undefined -fno-sanitize-recover=all \
    tests/contest_hld_topk.cpp -o "$RUNNER_TEMP/contest-hld-topk"
"$RUNNER_TEMP/contest-hld-topk"
