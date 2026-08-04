# Napušteni dungeon
19234 - Aleksa Cvetkovic  
Napušteni dungeon osvetljen bakljama, sa zamkom koja se aktivira na komandu igrača i propada zajedno sa sadržajem, sa Bloom efektom oko baklji, i osvetljenjem podesivim preko GUI panela.
## Controls
W, A, S, D -> kretanje kamerom  
Miš -> rotacija kamere / pogled  
E -> pokreće zamku (event chain: upozorenje bojom baklji -> propadanje pločice)  
F2 -> otvara/zatvara GUI panel za podešavanje osvetljenja  
ESC -> izlazak iz aplikacije
## Features
### Fundamental:
- [x] Model with lighting
- [x] Two types of lighting with customizable colors and movement through GUI or ACTIONS
- [x] {ACTION_X} --- AFTER_M_SECONDS---Triggers---> {EVENT_A} ---> AFTER_N_SECONDS---Triggers---> {EVENT_B}
### Group A:
- [ ] Frame-buffers with post-processing   
- [ ] Off-screen Anti-Aliasing  
- [ ] Parallax Mapping
- [x] Bloom with the use of HDR
### Group B:
- [ ] Deferred Shading  
- [ ] Point Shadows  
- [ ] SSAO
### Engine improvement:
- [ ] ...
## Models:
[KayKit Dungeon Remastered (CC0)](https://kaylousberg.itch.io/kaykit-dungeon-remastered)
## Textures
[KayKit Dungeon Remastered texture atlas (dungeon_texture.png, CC0)](https://kaylousberg.itch.io/kaykit-dungeon-remastered)
