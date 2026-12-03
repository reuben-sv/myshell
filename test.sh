#!/bin/bash
# Usage: ./test.sh [path-to-shell]   (default ./mysh)
MYSH=${1:-./myshell}
fails=0

# tokens printed by mysh, joined with '|'
tokens() { grep -o 'argv\[[0-9]*\]: .*' | tr '\n' '|'; }

report() {  # name expected actual
    if [ "$2" = "$3" ]; then echo "PASS: $1"
    else echo "FAIL: $1"; echo "  expected: [$2]"; echo "  actual:   [$3]"; fails=$((fails+1)); fi
}

# run NAME INPUT EXPECTED_TOKENS  (INPUT may contain \t \xHH \n escapes)
run() { report "$1" "$3" "$(printf '%b' "$2" | $MYSH 2>/dev/null | tokens)"; }
# runraw NAME INPUT EXPECTED_TOKENS  (INPUT taken literally, newline added)
runraw() { report "$1" "$3" "$(printf '%s\n' "$2" | $MYSH 2>/dev/null | tokens)"; }

run "1 baseline"          'ls -l\n'            'argv[0]: ls|argv[1]: -l|'
run "2 extra spaces"      '  ls   -l  \n'      'argv[0]: ls|argv[1]: -l|'
run "3 tabs"              '\tls\t-l\n'         'argv[0]: ls|argv[1]: -l|'
run "4 whitespace only"   '   \t  \n'          ''
run "5 empty line"        '\n'                 ''
run "6 one word"          'ls\n'               'argv[0]: ls|'
run "7 one char"          'a\n'                'argv[0]: a|'
run "8 CRLF"              'ls\r\n'             'argv[0]: ls|'
run "9 formfeed/vtab"     'a\fb\vc\n'          'argv[0]: a|argv[1]: b|argv[2]: c|'
runraw "10 percent signs" 'echo %s %d'         'argv[0]: echo|argv[1]: %s|argv[2]: %d|'
runraw "11 no quoting"    'echo "a b"'         'argv[0]: echo|argv[1]: "a|argv[2]: b"|'
run "14 no final newline" 'ls'                 'argv[0]: ls|'
run "15 two commands"     'ls\npwd\n'          'argv[0]: ls|argv[0]: pwd|'

# 16: immediate EOF should exit cleanly with status 0
$MYSH </dev/null >/dev/null 2>&1; report "16 empty stdin exit status" "0" "$?"

# 17: 500 words
w500=$(python3 -c "print(' '.join(['w']*500))")
report "17 500 words" "500" "$(printf '%s\n' "$w500" | $MYSH 2>/dev/null | grep -c 'argv\[')"

# 18: 512 one-char words = exactly 1023 chars
w512=$(python3 -c "print(' '.join(['a']*512))")
report "18 512 words at limit" "512" "$(printf '%s\n' "$w512" | $MYSH 2>/dev/null | grep -c 'argv\[')"

# 19-21: single long words
for n in 1022 1023 1024; do
    w=$(python3 -c "print('a'*$n)")
    if [ "$n" -le 1023 ]; then exp="argv[0]: $w|"; else exp=""; fi
    runraw "$((n-1002)) word of $n chars" "$w" "$exp"
done

# 21b: the 1024 case must print an error on stderr (exactly one line)
w=$(python3 -c "print('a'*1024)")
report "21b stderr line for 1024" "1" "$(printf '%s\n' "$w" | $MYSH 2>&1 >/dev/null | wc -l)"

# 22: 2000-char line, then ls: leftover discarded, ls still runs
w=$(python3 -c "print('a'*2000)")
report "22 recover after long line" "argv[0]: ls|" "$(printf '%s\nls\n' "$w" | $MYSH 2>/dev/null | tokens)"

# 23: 1023 spaces then newline: no tokens
sp=$(python3 -c "print(' '*1023)")
runraw "23 spaces at limit" "$sp" ""

echo "$fails failure(s)"