Letakkan 2 hal ini di folder ini (tidak bisa disertakan otomatis):

1) stb_image.h  -> https://github.com/nothings/stb/blob/master/stb_image.h  (download "Raw")
   Hasil akhir: third_party/stb_image.h

2) GLAD (OpenGL 3.3, Core, Language C/C++) -> https://glad.dav1d.de  (atau glad2 web generator)
   Pilih: gl Version 3.3, Profile Core, Generate a loader. Ekstrak zip-nya sehingga menjadi:
     third_party/glad/include/glad/glad.h
     third_party/glad/include/KHR/khrplatform.h
     third_party/glad/src/glad.c
