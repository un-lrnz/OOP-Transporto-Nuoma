# Projekto architektura

Qt grafinis langas (PagrindinisLangas) iskviecia NuomosSistema klases metodus. NuomosSistema turi DuomenuBaze objekta ir prisijungusio naudotojo rodykle. DuomenuBaze siuncia HTTPS uzklausas i Supabase. Transporto klases skaiciuoja preliminaria kaina C++ puseje, o PostgreSQL funkcija ja perskaiciuoja pries rezervuojant.

## Objektinis programavimas

- Transportas yra abstrakti klase, realizuojanti INuomojamas sasaja.
- Automobilis, Elektromobilis, Motociklas ir Dviratis paveldi bendrus duomenis.
- Kainai skaiciuoti naudojami virtualus metodai bei metodo perkrova.
- Naudotojas yra abstrakti klase, Klientas ir Administratorius nustato vaidmeni.
- NuomosSistema turi DuomenuBaze objekta (kompozicija), sesija valdoma unique_ptr.
- Rezervacija yra atskira modelio klase. Rezervaciju statusas apskaiciuojamas Rezervacija klases metodu pagal datas ir atsaukimo pozymi.

## PostgreSQL

Penki rinkiniai: profiliai, administratoriai, transportas, rezervacijos, mokejimai.
Auth paskyros saugomos atskirai Supabase Auth. RLS apsaugo kiekviena lentele. RPC funkcijos leidzia rezervuoti, atsaukti, tvarkyti transporta ir perziureti ataskaitas pagal role. Rezervacija ir mokejimas irasomi atomiskai, kainos fiksuojamos tiksliai numeric(10,2) (eurai su dviem skaitmenimis po kablelio).
Datoms taikomas [pradzia,pabaiga) intervalas, naudojama Vilniaus laiko zona.
Testinis mokejimas nera bankinis pervedimas. Korteles duomenys nepatenka i API ir DB.
GitHub Actions kompiliuoja Windows EXE ir Qt bibliotekas i viena parsisiunciama aplanka.

## UC susiejimas

UC1-2: registracija, prisijungimas ir atsijungimas.
UC3-5: katalogas, paieska, datos ir kaina.
UC6-8: testinis mokejimas, rezervavimas, perziura, atsaukimas.
UC9-12: transporto parko valdymas, rezervaciju valdymas, klientu informacija ir ataskaitos.
