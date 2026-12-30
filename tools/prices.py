# Puts the prices of the PC mod's lists (art/wear.txt, cloaks.txt, pets.txt) into the C lists, without making any picture or model again.
#   python3 prices.py <folder with the PC mod's .cs files>
import re,sys,os
D=sys.argv[1]; OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','src')
def lines(n): return [l for l in open(D+'/art/'+n,encoding='utf8').read().split('\n') if l and l[0]!='#']
def put(name,rows):
    f=OUT+'/'+name; s=open(f,encoding='utf8').read(); n=0
    for find,price in rows:
        s,k=re.subn(find,lambda m:m[1]+str(price),s,count=2); assert k==1,(name,find,k); n+=1
    open(f,'w',encoding='utf8').write(s); print(name,n)
w=[l.split('|') for l in lines('wear.txt')]; put('wear.inc',[(r'(\{ %d, "%s", "[^"]*", )\d+'%(a[0]=='cape',a[1]),int(a[3])) for a in w if len(a)>=10])
c=[l.split('|') for l in lines('cloaks.txt')]; put('cloaks.inc',[(r'(\{ "%s", "[^"]*", )\d+'%a[0],int(a[2])) for a in c if len(a)>=4])
p=[l[4:].split('|') for l in lines('pets.txt') if l.startswith('pet ')]; put('models.inc',[(r"(\{ \"%s\", \"%s\", '.', )\d+"%(a[0],re.escape(a[1])),int(a[3])) for a in p])
