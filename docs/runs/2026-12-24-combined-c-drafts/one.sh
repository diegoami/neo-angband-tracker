#!/bin/bash
# one.sh variant race class seed turns secs
S=${S:?set S to the folder that holds the builds}
d=$(mktemp -d $S/play/tmp.XXXX); cp $S/$t/src/borg/borg.txt $d/; cd $S/$b/game
r=$(ASAN_OPTIONS=detect_leaks=0:halt_on_error=1:abort_on_error=0 LC_ALL=C.UTF-8 P_PROFILE=$d P_SEED=$4 P_RACE=$2 P_CLASS=$3 P_TURNS=$5 P_SECS=$6 timeout -k 5 $(($6+20)) $S/play/play-$v -v 2>&1 | grep -aE "RESULT|SETUPFAIL|NOTE|ERROR: Add|SUMMARY|runtime error|    #[0-9] " | head -20)
echo "$v $3 seed=$4 $r"; rm -rf $d
