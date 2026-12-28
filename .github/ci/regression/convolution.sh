g++ -std=c++17 -O1 -I. -Iac-library -Wall -Wextra -Werror \
    -fsanitize=undefined -fno-sanitize-recover=all \
    tests/convolution.cpp -o "$RUNNER_TEMP/convolution"
"$RUNNER_TEMP/convolution"
clang++ -std=c++20 -O2 -I. -Iac-library -Wall -Wextra -Werror -DCONVOLUTION_PORTABLE \
    tests/convolution.cpp -o "$RUNNER_TEMP/convolution-portable"
"$RUNNER_TEMP/convolution-portable"
