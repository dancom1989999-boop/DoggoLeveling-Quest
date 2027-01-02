from grab import *
want={'AvatarCustomization','NetworkCosmetics'}
for o in env.objects:
    if o.type.name=='GameObject':
        g=o.read(); 
        if g.m_Name in('CustomizeMenu','Cutomizer','Customizer','ErenHead'):
            t=g.m_Components[0].deref().read(); p=up(t); print('\n####',o.assets_file.name,p)
            if g.m_Name!='ErenHead' or 'Network' in p or 'Joined' in p: tree(t)
