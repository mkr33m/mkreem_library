# Sourced by Bash only in the individual regression suites. Preserve the
# original compiler command for anything outside the tested compile-and-link
# form (notably -fsyntax-only, stdin, custom linker flags or generated files).
unset BASH_ENV
export CCACHE_NODIRECT=1 CCACHE_COMPILERCHECK=content CCACHE_MAXSIZE=64M
# The GCC driver uses a separate frontend and assembler. Hash both as well.
export CCACHE_EXTRAFILES="$(g++ -print-prog-name=cc1plus):$(command -v as)"

compile_regression() {
    local compiler=$1 arg output
    local -a flags=() link_flags=() sources=() objects=()
    shift
    if (( $# < 4 )) || [[ ${@: -2:1} != -o || ${!#} != "$RUNNER_TEMP/"* ]]; then
        command "$compiler" "$@"
        return
    fi
    output=${!#}
    for arg in "${@:1:$#-2}"; do
        case "$arg" in
            tests/*.cpp) sources+=("$arg") ;;
            -std=c++*|-O[0123]|-g|-Wall|-Wextra|-Werror|-fsanitize=*|-fno-sanitize-recover=all|-funsigned-char)
                flags+=("$arg")
                link_flags+=("$arg") ;;
            -D*) flags+=("$arg") ;;
            *) command "$compiler" "$@"; return ;;
        esac
    done
    if (( ! ${#sources[@]} )); then
        command "$compiler" "$@"
        return
    fi
    for arg in "${sources[@]}"; do
        objects+=("$output.${#objects[@]}.o")
        ccache "$compiler" "${flags[@]}" -c "$arg" -o "${objects[-1]}" || return $?
    done
    # Relink every invocation, retaining sanitizers but not preprocessor flags.
    command "$compiler" "${link_flags[@]}" "${objects[@]}" -o "$output"
}

g++() { compile_regression g++ "$@"; }
clang++() { compile_regression clang++ "$@"; }
