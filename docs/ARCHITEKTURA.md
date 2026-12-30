# Projekto architektura

## Kaip veiks sistema

C++ konsoline programa naudojama kompiuteryje, o duomenys bus saugomi Supabase PostgreSQL debesyje. Programa per HTTPS kreipsis i Supabase REST API. Naudotojai prisijungs per Supabase Auth.

GitHub laikomas kodas ir SQL failai. Slaptazodziu repozitorijoje nera.

## Duomenu baze

Supabase projektas: `xzutcqltsyetgtlhwmav`, regionas `eu-north-1`.

2026-12-30 sukuriau keturias lenteles:

1. `profiliai` - naudotoju vardai, susieti su Auth paskyromis.
2. `administratoriai` - kuriems naudotojams suteiktos administratoriaus teises.
3. `transportas` - nuomojamos transporto priemones ir ju kainos.
4. `rezervacijos` - kliento, transporto, datu ir sumos duomenys.

Ijungtas RLS, kad naudotojas negaletu matyti kito kliento rezervaciju. Transporto sarasas matomas viesai. Kol kas nera galimybes tiesiogiai rasyti rezervaciju is kliento programos, nes reikia papildomos serverio patikros.

## Kas dar liko

- Prijungti C++ prie Supabase REST API.
- Registracija ir prisijungimas per Supabase Auth.
- Saugus rezervacijos sukurimas ir atsaukimas.
- Administratoriaus teises, transporto ir rezervaciju valdymas.
- Pilni UC1-UC12 testai.
- Windows .exe patikrinimas kitame kompiuteryje.

## Saugumas

C++ programoje bus naudojamas tik publishable key. Database password ir secret/service_role raktas nebus saugomi kode. Serveris tikrins naudotojo teises, rezervacijos datas ir kainas.
