from PIL import Image
import os
image = Image.open(".\\image.ppm")
#gets the path of the desktop through a custom environment variable i set up
desktop = os.getenv("DESKTOP")
if(not (desktop is None)):
    desktop = desktop.strip('"')
    image.save( desktop + "\\image.png")
    print("\nconverted to png! :))")
else:
    print("could not find desktop")