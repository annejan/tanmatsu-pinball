#!/bin/sh
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: MIT
#
# Makes components/illusions/gen from a clone of
# github.com/voobrazimoe/pinball-illusions-native (66ea378), with its modules
# downloaded. Needs Go.
#   tools/go2cpp/translate.sh <clone>
set -eu
here=$(cd "$(dirname "$0")" && pwd)
out=$here/../../components/illusions/gen
from="pinball-illusions-native 66ea378"
tool=$(mktemp)
trap 'rm -f "$tool"' EXIT
(cd "$here" && go build -o "$tool" .)
cd "$1"
"$tool" -dir internal/port -ns port -out "$out" -name port -source "internal/port of $from" \
    -include cpu.h -extra Game:game_extra.h \
    -drop firstScores,loading,findMode,start,intro,silentMenu,menu \
    -files balls,bounce,controls,corridor,display,draw,flippers,games,goals,hit,lamps,load,pictures,port,rules,score,screen,script,setup,sound,states,tables,targets,text,touch,boot:const \
    -skip Game.archive,Game.pages,Game.Picture,Game.Settings,Install,"type videoGame",Game.run,Game.typeName,Game.ofTable,Game.TableRoutines,Game.module,Game.driver,Game.driverAt,Game.loadDriver,Game.askCD,Game.controlCD,Game.setCDVolume,Game.lockCD,Game.readTracks,Game.d8,Game.d16,Game.s16,Game.d32,Game.p8,Game.p16,Game.p32,Game.big16,Game.big32 \
    -pure d8,d16,d32,s16,big16,big32,vars,record,layer,Base,index
"$tool" -dir internal/sound -ns sound -out "$out" -name sound -source "internal/sound of $from" \
    -include sound_extra.h -set Rate=44100 \
    -files driver,module,periods,smooth -skip New,Driver.Load,Driver.Unload,Driver.Position,decode,Driver.Render -pure len
