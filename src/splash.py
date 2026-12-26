from PIL import Image,ImageDraw,ImageFont
im=Image.new("RGB",(1024,768)); d=ImageDraw.Draw(im)
for y in range(768): d.line([(0,y),(1023,y)],fill=(12+y*20//768,13+y*10//768,46+y*42//768))
f="/usr/share/fonts/truetype/dejavu/DejaVuSans%s.ttf"
d.text((512,150),"WaveOS 4",font=ImageFont.truetype(f%"-Bold",72),fill=(255,192,200),anchor="mm")
d.text((512,235),"Загрузка… подождите",font=ImageFont.truetype(f%"",28),fill=(200,196,232),anchor="mm")
im.save("splash.png")
