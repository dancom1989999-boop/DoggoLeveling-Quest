# all doors: bash make.sh
M=/root/x/DoggoMods-1.0.0/source/mods; D=$(dirname $(readlink -f $0))
python3 $D/doors.py $M Bosses Ape Eren Jaw Colossal Rod Ymir Founder && python3 $D/doors.py $M Games Games NewGames Paintball Ctf Dodge Races Shigan && python3 $D/doors.py $M Dungeon Dungeon Rooms Arms Beasts Rebels Mountain
