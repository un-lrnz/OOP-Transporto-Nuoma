-- Pradine duomenu bazes struktura. Supabase PostgreSQL pradiniai duomenys ir RLS.
-- Paskyru slaptazodziai saugomi tik per Supabase Auth, ne siose lentelese.

create table if not exists public.profiliai (
    id uuid primary key references auth.users(id) on delete cascade,
    vardas text not null check (length(trim(vardas)) between 1 and 120),
    created_at timestamptz not null default now()
);

-- Administratoriaus teises suteikiamos tik patikimai per SQL/dashboard, ne kliento API.
create table if not exists public.administratoriai (
    naudotojo_id uuid primary key references auth.users(id) on delete cascade
);

create table if not exists public.transportas (
    id bigint generated always as identity primary key,
    tipas text not null check (tipas in ('automobilis', 'elektromobilis', 'motociklas', 'dviratis')),
    marke text not null check (length(trim(marke)) > 0),
    modelis text not null check (length(trim(modelis)) > 0),
    kaina_parai numeric(10,2) not null check (kaina_parai >= 0),
    aktyvus boolean not null default true,
    created_at timestamptz not null default now()
);

create table if not exists public.rezervacijos (
    id bigint generated always as identity primary key,
    kliento_id uuid not null references auth.users(id),
    transporto_id bigint not null references public.transportas(id),
    pradzia date not null,
    pabaiga date not null,
    suma numeric(10,2) not null check (suma >= 0),
    busena text not null default 'aktyvi' check (busena in ('aktyvi','atsaukta')),
    created_at timestamptz not null default now(),
    constraint teigiamas_intervalas check (pabaiga > pradzia)
);
create index if not exists idx_rezervacijos_transportas on public.rezervacijos(transporto_id, pradzia, pabaiga);
create index if not exists idx_rezervacijos_klientas on public.rezervacijos(kliento_id);

-- Neleidziamos persidengiancios aktyvios nuomos tam paciam transportui.
create schema if not exists extensions;
create extension if not exists btree_gist with schema extensions;
alter table public.rezervacijos
    add constraint nesikertancios_rezervacijos
    exclude using gist (transporto_id with =, daterange(pradzia, pabaiga, '[)') with &&)
    where (busena = 'aktyvi');

-- RLS pagal nutylejima draudzia prieiga be politikos.
alter table public.profiliai enable row level security;
alter table public.administratoriai enable row level security;
alter table public.transportas enable row level security;
alter table public.rezervacijos enable row level security;

create policy profilis_savo_skaitymas on public.profiliai for select to authenticated using (id = (select auth.uid()));
create policy profilis_savo_idejimas on public.profiliai for insert to authenticated with check (id = (select auth.uid()));
create policy profilis_savo_keitimas on public.profiliai for update to authenticated using (id = (select auth.uid())) with check (id = (select auth.uid()));

create policy administratoriaus_savo_teises on public.administratoriai for select to authenticated using (naudotojo_id = (select auth.uid()));

create policy transporto_viesas_skaitymas on public.transportas for select to anon, authenticated using (aktyvus = true);

-- Tik klientas mato savo rezervacijas. Administratoriaus skaitymui bus sukurtas atskiras patikimas endpoint.
create policy rezervacijos_savo_skaitymas on public.rezervacijos for select to authenticated using (kliento_id = (select auth.uid()));

-- Kol kas klientas negali tiesiogiai keisti transporto ir rezervaciju.
-- Rezervacija kuriama per saugu serverio RPC, kuris is naujo apskaiciuoja kaina,
-- tikrina laikotarpi ir leidimus. Nenaudoti kliento pateikiamos 'suma'.

-- Tik minimalios prieigos teises Data API. RLS riboja eilutes.
revoke all on table public.profiliai, public.administratoriai, public.transportas, public.rezervacijos from anon, authenticated;
grant select on public.transportas to anon, authenticated;
grant select, insert, update on public.profiliai to authenticated;
grant select on public.administratoriai, public.rezervacijos to authenticated;
