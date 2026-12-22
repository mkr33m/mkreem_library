# Check LIS release and portable variants
g++ -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror tests/lis.cpp -o "$RUNNER_TEMP/lis-release"
"$RUNNER_TEMP/lis-release"
g++ -std=c++17 -O2 -DMKREEM_LIS_PORTABLE -Wall -Wextra -Werror tests/lis.cpp -o "$RUNNER_TEMP/lis-portable"
"$RUNNER_TEMP/lis-portable"

# Compile and run the LIS examples
python .github/scripts/check_lis_examples.py
