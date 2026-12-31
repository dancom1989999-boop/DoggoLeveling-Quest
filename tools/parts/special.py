KEEP={}      # (class, member): the line for the door itself
# copied as they are: what must work, or be shown in the menu, also without the mod
COPY={'Games':'Host Not Name Places People HeadOf Init About AboutOf','Paintball':'Init Weapon B Weapons Owns Chosen','Races':'Init','Ctf':'Init','NewGames':'BestTime BestRange',
      'Arms':'Arm All Item Items Up Ups Armour ArmourPrice Better Class Count HasShield Mine Owns Room WantsShield','Dungeon':'NextHard'}
n=lambda i:f'Parts.Need(Parts.{i});'
NOT_HERE={('Games','Start'):n('Games'),('Games','Event'):n('Games'),('Races','AddPoint'):n('Games'),('Races','StartRace'):n('Games'),('Races','Rings'):n('Games'),('NewGames','GoCourse'):n('Games'),('Paintball','Use'):n('Games'),
 ('Beasts','Summon'):n('Dungeon'),('Mountain','Summon'):n('Dungeon'),('Rebels','Summon'):n('Dungeon'),('Dungeon','Begin'):n('Dungeon'),
 ('Beasts','Count'):'10',('Beasts','Slow'):'1f',('Rooms','Tint'):'hex',('Ctf','Run'):'1f',('Games','MyPick'):'-1',
 **{('Arms',m):n('Dungeon') for m in('BuyArmour','BuyItem','BuyUp','Use','UseShield')},
 **{(c,'Summon'):n('Bosses') for c in('Ape','Eren','Jaw','Colossal','Rod','Ymir','Founder')},**{(c,'Status'):'Parts.Missing(Parts.Bosses)' for c in()}}
SKIP=set()
NOT_HERE[('Beasts','Name')]='new[] { "Monkey King", "Storm Roc", "Sand Wyrm", "Widow Queen", "Kraken", "Ember Dragon", "Stone Golem", "Ghost Samurai", "Wall Ripper", "Giant Lumberjack" }[which]'
NOT_HERE[('Beasts','Stat')]='new[] { "monkey", "roc", "wyrm", "widow", "kraken", "ember", "golem", "samurai", "ripper", "jack" }[which]'
