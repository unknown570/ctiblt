im not gonna paste the whole vctx specs here, but heres the most important info:



* width and height must be a multiple of 2
* max resolution is **640x480**, but its recommended to stay below **320x240**
* use only the vctx256 color pallette *(unknown colors turn into white)*
* use only **3 channels**, png file with 4 channels *(alpha)* will result in completly white BLT file

-------------------------------

to build this by yourself you need to have g++ from mingw64 <br>
you can run v.bat to build

