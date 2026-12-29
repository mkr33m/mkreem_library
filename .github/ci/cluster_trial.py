import subprocess
for cc in ['g++ -std=c++17 -O1 -fsanitize=address,undefined -fno-sanitize-recover=all','clang++ -std=c++20 -O3 -DNDEBUG']:
    print(cc)
    subprocess.run(cc.split()+['-Wall','-Wextra','-Werror','tests/online_stress.cpp','-o','/tmp/online'],check=True)
    subprocess.run(['/tmp/online'],check=True)
