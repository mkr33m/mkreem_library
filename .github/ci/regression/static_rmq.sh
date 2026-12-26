# Static range minima and offline performance tools. No judge or AI account required.
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
    tests/static_rmq.cpp -o "$RUNNER_TEMP/static-rmq"
"$RUNNER_TEMP/static-rmq"
python3 -B tests/test_submission.py
python3 -B tests/test_neon_review.py
python3 -B tests/test_compare_verify.py
