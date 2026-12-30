# Transporto priemoniu nuomos sistema (C++ OOP)

Tai mano objektinio programavimo projektas. Kuriu transporto nuomos sistema, kurioje klientai gales perziureti transporta, apskaiciuoti kaina ir atlikti rezervacijas. Administratorius veliau gales tvarkyti transporto priemones ir rezervacijas.

## Kas jau padaryta

- Sukurtos transporto klases: Transportas, Automobilis, Elektromobilis, Motociklas ir Dviratis.
- Yra INuomojamas sajasa, paveldimumas, abstrakti klase, polimorfizmas ir kainos skaiciavimas.
- Sukurta Rezervacija klase ir pradiniai automatizuoti testai.
- Supabase PostgreSQL projekte sukurta duomenu baze (2026-12-30).
- Sukurtos keturios lenteles: profiliai, administratoriai, transportas, rezervacijos.
- Visoms lentelems ijungtas RLS, nustatytos pradines teises.
- Ideti keturi transporto pavyzdziai.

**Svarbu:** programa dar nera pilnai prijungta prie Supabase. Prisijungimas ir UC1-UC12 dar neuzbaigti. Duomenu baze sukurta, bet autentifikacijos bei rezervaciju rasymo funkcijos dar kuriamos.

## Kaip paleisti

Reikia CMake ir C++17 kompiliatoriaus:

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Dabar paleidziama OOP modelio demonstracija. Windows .exe su internetine duomenu baze dar neparuostas.

## Supabase

Projektas: `xzutcqltsyetgtlhwmav`

API URL: `https://xzutcqltsyetgtlhwmav.supabase.co`

- `database/schema.sql` - duomenu bazes struktura ir RLS teises.
- `database/seed.sql` - transporto pavyzdziai.
- `.env.example` - reikalingi kliento nustatymai, be slaptu raktu.

Neikelti duomenu bazes slaptazodzio ar `service_role` / `secret` rakto i GitHub ir C++ programa.

## Planuojamos funkcijos

UC1 registracija; UC2 prisijungimas; UC3 transporto perziura; UC4 filtravimas; UC5 kainos skaiciavimas; UC6 rezervavimas; UC7 savo rezervaciju perziura; UC8 atsaukimas; UC9 transporto tvarkymas; UC10 rezervaciju administravimas; UC11 klientu informacija; UC12 ataskaitos.

## Aplankai

- `include/` - klasiu antrastes.
- `src/` - C++ kodas.
- `tests/` - programos testai.
- `database/` - SQL failai.
- `docs/` - projekto paaiskinimai.
