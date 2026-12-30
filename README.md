# Transporto priemoniu nuomos sistema (C++ OOP)

Tai mano objektinio programavimo kursinis projektas. Klientas gali rasti transporta, apskaiciuoti kaina, rezervuoti ir atlikti testini mokejima. Administratorius valdo transporta, rezervacijas, klientu sarasa ir ataskaitas.

## Paleidimas Windows kompiuteryje

1. GitHub repozitorijoje atsidaryti **Actions** ir naujausia sekminga **C++ build and tests** paleidima.
2. Atsisiusti artefakta `TransportoNuoma-Windows` ir isskleisti visa ZIP aplanka.
3. Paleisti `TransportoNuomaGUI.exe`. Salia esanciu DLL ir katalogu neistrinti.
4. Reikalingas internetas. Atskirai Qt, SQLite ar Supabase diegti nereikia.

Jei norima kompiliuoti koda is naujo, reikalingi CMake, C++17 kompiliatorius ir Qt 6 (Widgets, Network):

```bash
cmake -S . -B build -DNUOMA_QT=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Be Qt galima kompiliuoti OOP demonstracine programa ir modelio testus (nepridedant `-DNUOMA_QT=ON`).

## Kaip naudotis

- Svecio lange galima filtruoti transporta ir skaiciuoti kaina.
- Registruojantis reikia vardo, el. pasto, bent 8 simboliu slaptazodzio. Jei Supabase praso, patvirtinti pasta.
- Prisijunges klientas pasirenka transporta bei datas ir atlieka demonstracini apmokejima.
- Testiniai mokejimo duomenys: `4242 4242 4242 4242`, `12/30`, `123`. Tikros korteles duomenu vesti negalima. Serveris negauna korteles numerio, galiojimo ar CVC.
- Rezervacijos rodomos skiltyje Mano rezervacijos. Atsaukti galima tik busima rezervacija.
- Administratorius mato papildomas skiltis: transporto valdymas, rezervaciju valdymas, klientai, ataskaitos.

## Administratoriaus paskyra

Pirmiausia reikia uzregistruoti ir patvirtinti paskyra. Supabase projekto administratorius SQL Editor lange suteikia teises tik pasirinktai paskyrai:

```sql
insert into public.administratoriai(naudotojo_id)
select id from auth.users where lower(email) = lower('CIA_ADMIN_EL_PASTAS')
on conflict do nothing;
```

Prisijungti is naujo, kad meniu persikrautu. Klientai negali patys sau suteikti teisiu.

## Duomenu baze

Projektas: `xzutcqltsyetgtlhwmav`, API URL: `https://xzutcqltsyetgtlhwmav.supabase.co`.

- `database/schema.sql`: pradine struktura, `database/seed.sql`: pradinis transportas (naujai DB).
- `database/migrations/`: papildomos migracijos, vykdomos is eiles. Esamame projekte ju kartoti nereikia.
- `database/test_integration.sql`: integraciniai testai su RLS ir testiniu mokejimu; testiniai duomenys atsaukiami transakcijos pabaigoje. Vykdyti per SQL Editor kokybes patikrai.
- `resources/style.qss`: grafinio meniu stilius.
- `include/`, `src/`: klases ir programos kodas.
- `tests/`: OOP ir kainodaros testai.

Kodas naudoja tik programai skirta publishable key. Supabase Auth valdo slaptazodzius. Database password ir service_role raktu negalima deti i GitHub ar EXE.

## Kainodara

Automobilis ir elektromobilis: paros kaina x dienos. Motociklas: papildomi 5 EUR per para. Dviratis: nuomojant bent 3 dienas taikoma 20% nuolaida. Serveris tikrina uzimtuma ir perskaiciuoja kaina pries rezervuojant. Apmoketa suma fiksuojama rezervacijos ir testinio mokejimo irasuose. Realus mokejimai nera vykdomi.
