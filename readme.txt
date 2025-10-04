4 ekim 2025

.elf dosyası üretiliyor ama çalışıyor mu test edilmedi
linker flag'lerinde -nostartfiles var. çünkü startup'ı kendim verdim fakat C++ lib'lerini kullanmak istiyoruz (memcpy etc..)
linker flag'lerinde --specs=nosys.specs var. syscall_shim.cc olmasına rağmen bu flag weak ve bu flag olmazsa runtime'da hata alabilirim
