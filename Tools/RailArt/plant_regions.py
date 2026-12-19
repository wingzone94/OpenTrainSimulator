"""Pixel rectangles shared by the seed-based atlas and the metre-scale plant kit.
Top left origin. The UV builder inverts Y once at the Blender boundary.
"""
SIZE=2048
SHOOTS=tuple((512*i,0,512,512) for i in range(4))
CANOPY=((0,512,1024,512),(1024,512,1024,512))
TUFTS=tuple((512*i,1024,512,512) for i in range(4))
BARK=(0,1536,256,512)
BLADES=tuple((256+64*i,1536,64,512) for i in range(4))
FERN=(512,1536,512,512)
PLUME=(1024,1536,256,512)
BLOOM=(1280,1536,256,512)
VINE=(1536,1536,512,512)

def uv(rect,u,t):
    x,y,w,h=rect
    return ((x+3+u*(w-6))/SIZE,1-(y+3+(1-t)*(h-6))/SIZE)
