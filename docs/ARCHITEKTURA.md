# Architektura ir kitas etapas

1. Windows C++17 konsoline programa; OOP klases padalintos i `.hpp` ir `.cpp`.
2. GitHub saugo tik koda, SQL struktura, testus ir dokumentacija. Duomenu bazes ir slaptu raktu GitHub'e nera.
3. Debesies saugykla: Supabase PostgreSQL (dar nesukurta / nepaleista).
4. Duomenu prieiga planuojama per HTTPS ir Supabase Auth naudotojo zetonus; public publishable key nera administratoriaus raktas.
5. Rezervaciju rasymas turi eiti per patikima RPC arba backend API, kuris kontroliuoja kaina, uzimtuma, teises ir bukles keitimus. Negalima tiesiogiai pasitiketi C++ kliento skaiciuojama suma.
6. Pasibaigus darbams isbandyti isleidimo .exe kitoje Windows sistemoje, GitHub Releases ir Supabase prieiga.

Pastaba: `database/schema.sql` dar nebandytas Supabase vykdymo aplinkoje ir nera galutine schema.
