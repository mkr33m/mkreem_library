import subprocess
for name in ['link_cut_tree','offline_dynamic_tree']:
    for opts in ['clang++ -std=c++20 -O3 -DNDEBUG','g++ -std=c++17 -O1 -fsanitize=address,undefined -fno-sanitize-recover=all']:
        print(name,opts)
        subprocess.run(opts.split()+['-Wall','-Wextra','-Werror','tests/'+name+'.cpp','-o','/tmp/x'],check=True)
        subprocess.run(['/tmp/x'],check=True)
        print('ok')
