LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)
LOCAL_MODULE    := doggoleveling
LOCAL_LDLIBS    := -llog -lm -ldl
LOCAL_CFLAGS    := -O2 -fvisibility=hidden -funwind-tables -DSRC=\"$(LOCAL_PATH)/../src\"
LOCAL_SRC_FILES := $(addprefix ../src/,main.c maps.c il2.c menu.c progress.c fair.c help.c weapons.c spears.c net.c models.c players.c pets.c skins.c frost.c mountain.c rebels.c moves.c sfx.c config.c world.c arena.c paint.c ctf.c ball.c games.c races.c admin.c owner.c wear.c cloak.c beasts.c dungeon.c arms.c ruins.c rip.c breach.c forest.c air.c sky.c titans.c crazy.c wallfile.c rooms.c quality.c extra.c party.c tidy.c ape.c eren.c jaw.c colossal.c solo.c kit.c flares.c lists.c board.c looks.c female.c ways.c records.c update.c inlineHook.c relocate.c)
include $(BUILD_SHARED_LIBRARY)
