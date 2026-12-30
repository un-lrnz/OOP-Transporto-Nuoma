# Transporto priemoniu nuomos sistema (C++ OOP)

Kursinio darbo projektas: klasiu hierarchija, inkapsuliacija, abstrakcija, dinaminis ir statinis polimorfizmas, sajasa ir daugiapakopis paveldejimas.

## Busena

**0.1.0: tik veikiantis OOP pagrindas, dar ne pilna nuomos sistema.** Dabar yra transporto klases, kainos skaiciavimas, rezervacijos busenos modelis ir automatizuoti testai. Kliento/administratoriaus prisijungimas, duomenu baze ir UC1-UC12 dar nerealizuoti.

## Kompiliavimas (CMake, C++17)

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Windows kompiuteryje reikia tureti C++17 kompiliatoriu ir CMake; siame etape parengtas pradinio kodo build, ne isleidimo .exe.

## Supabase / PostgreSQL

`database/schema.sql` pateikia planuojama pradine duomenu bazes struktura su RLS. **SQL dar nepaleistas Supabase projekte.** Jis reikalauja papildomo autentifikacijos ir autorizacijos testavimo. Administratoriai turi buti paskirti patikimu serverio veiksmu, ne kliento nustatymais. Niekada nekelti `service_role` / `secret` rakto i C++ kliento programa arba GitHub.

## Planuojami UC

UC1 registracija; UC2 prisijungimas; UC3 transporto perziura; UC4 filtravimas; UC5 kainos skaiciavimas; UC6 rezervavimas; UC7 rezervaciju perziura; UC8 atsaukimas; UC9 transporto tvarkymas; UC10 rezervaciju administravimas; UC11 klientu informacija; UC12 ataskaitos.

## Aplankai

- `include/` – klasiu deklaracijos ir Doxygen komentarai.
- `src/` – C++ realizacijos.
- `tests/` – CTest testai.
- `database/` – SQL struktura ir debesijos integracijos planas.
- `docs/` – architekturos pastabos.
