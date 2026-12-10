#!/bin/sh
# usage: shoot.sh <name> keys...   -> shots/<name>*.png (2x)
name=$1; shift
rm -f shots/*.bmp
./sim.exe ../../out shots "$@"
for f in shots/*.bmp; do
  b=$(basename $f .bmp)
  python -c "from PIL import Image; Image.open('$f').resize((640,480),Image.NEAREST).save('shots/${name}_$b.png')"
done
rm -f shots/*.bmp
