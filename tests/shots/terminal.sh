#!/usr/bin/env bash
# A picture of every view of the terminal interface, under a virtual display
# usage: terminal.sh <program> <folder>   (inside xvfb-run; needs xterm, xdotool and ImageMagick)
set -euo pipefail

program=$1
folder=$2

# One run: <columns>x<rows> <light|dark>
pictures()
{
    local size=$1 theme=$2 background=black foreground=gray90
    local prefix="tty-$size-$theme" window pid

    if [[ $theme == light ]]; then
        background=white
        foreground=black
    fi
    "$program" settings theme "$theme" > /dev/null
    xterm -geometry "$size+0+0" -fa 'DejaVu Sans Mono' -fs 11 -bg "$background" -fg "$foreground" \
        -title shots -e "$program" tty &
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
    xdotool key --window "$window" Escape q
    sleep 1
    kill "$pid" 2> /dev/null || true # the xterm started above, when q did not end it
    wait "$pid" 2> /dev/null || true
}

pictures 80x24 dark
pictures 80x24 light
pictures 160x45 dark
pictures 160x45 light
