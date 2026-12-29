#!/usr/bin/env bash
# A picture of every view of the terminal interface, under a virtual display
# usage: terminal.sh <program> <folder>   (inside xvfb-run; needs xterm, xdotool and ImageMagick)
set -euo pipefail

program=$1
folder=$2

# One run: <columns>x<rows> <light|dark> <en|fr>
pictures()
{
    local size=$1 theme=$2 language=$3 background=black foreground=gray90 locale=C.UTF-8
    local prefix="tty-$size-$theme-$language" window pid

    if [[ $language == fr ]]; then locale=fr_FR.UTF-8; fi

    if [[ $theme == light ]]; then
        background=white
        foreground=black
    fi
    "$program" settings theme "$theme" > /dev/null
    # xterm drops the keys xdotool sends to a window unless it allows sent events
    LANG=$locale LC_ALL=$locale xterm -geometry "$size+0+0" -fa 'DejaVu Sans Mono' -fs 11 -bg "$background" -fg "$foreground" \
        +sb -xrm 'XTerm*allowSendEvents: true' -title shots -e "$program" tty &
    pid=$!
    sleep 3
    window=$(xdotool search --name shots | head -n 1)

    take()
    {
        local name=$1
        shift
        if (($#)); then xdotool key --window "$window" --delay 150 "$@"; fi
        sleep 1
        import -window "$window" "$folder/$prefix-$name.png"
    }

    take 01-start
    take 02-note Right Down Right Down Down Return
    take 03-full f
    take 04-links Tab
    take 05-graph g
    take 06-graph-deeper plus
    take 07-search Escape g slash r e l
    take 08-new Escape n
    take 09-keys Escape question
    take 10-delete Escape d
    take 11-rename Escape r
    # The same picture before and after the keys: they did not arrive
    if cmp -s <(convert "$folder/$prefix-01-start.png" rgb:-) <(convert "$folder/$prefix-05-graph.png" rgb:-); then
        echo "terminal.sh: $prefix did not react to the keys" >&2
        exit 1
    fi
    xdotool key --window "$window" Escape q
    sleep 1
    kill "$pid" 2> /dev/null || true # the xterm started above, when q did not end it
    wait "$pid" 2> /dev/null || true
}

pictures 80x24 dark fr
pictures 80x24 light en
pictures 160x45 dark en
pictures 160x45 light fr
