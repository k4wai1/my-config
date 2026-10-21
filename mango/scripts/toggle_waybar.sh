#!/usr/bin/env bash
pkill -SIGUSR1 -x waybar || waybar &
