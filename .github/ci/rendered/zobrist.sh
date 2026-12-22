# Check Zobrist usage and Verify links
grep -Fq 'ZobristContext' _site/Others/ZobristHash.hpp.html
grep -Fq 'tests/verify/zobrist/abc250_e.test.cpp' _site/Others/ZobristHash.hpp.html
grep -Fq 'tests/verify/zobrist/abc367_f.test.cpp' _site/Others/ZobristHash.hpp.html
grep -Fq 'ZobristBoard' _site/Others/DynamicZobristHash.hpp.html
grep -Fq 'tests/verify/zobrist/abc224_d.test.cpp' _site/Others/DynamicZobristHash.hpp.html
