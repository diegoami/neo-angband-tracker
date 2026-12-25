# deep.sh class lev dep seed secs [A]
S=${S:?set S to the folder that holds the builds}; b=allR; [ "$6" = A ] && b=allA
d=$(mktemp -d $S/play/tmp.XXXX); cp $S/all/src/borg/borg.txt $d/; cd $S/$b/game
ASAN_OPTIONS=detect_leaks=0 LC_ALL=C.UTF-8 P_PROFILE=$d P_SEED=$4 P_RACE=${RACE:-Dunadan} P_CLASS=$1 P_LEV=$2 P_DEP=$3 P_TURNS=${TURNS:-3000000} P_SECS=$5 timeout -k 5 $(($5+30)) $S/play/play-deep$6 -v > $S/play/deep/$1-$2-$3-$4$6.txt 2>&1
