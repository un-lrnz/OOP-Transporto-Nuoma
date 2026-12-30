-- Rezervacijos, testiniai mokejimai ir administratoriaus funkcijos.
create schema if not exists private;
revoke all on schema private from public, anon, authenticated;
grant usage on schema private to anon, authenticated;

alter table public.transportas
    add column vietos integer,
    add column kubatura integer,
    add column baterija_kwh integer,
    add column elektrinis boolean;
-- Pradiniams transporto pavyzdziams pridedami trukstami duomenys.
update public.transportas set vietos = 5 where tipas in ('automobilis','elektromobilis');
update public.transportas set kubatura = 500 where tipas = 'motociklas';
update public.transportas set baterija_kwh = 60 where tipas = 'elektromobilis';
update public.transportas set elektrinis = false where tipas = 'dviratis';
alter table public.transportas add constraint transporto_ypatybes check (
    (case when tipas in ('automobilis','elektromobilis') then vietos is not null and vietos > 0 else vietos is null end)
    and (case when tipas = 'motociklas' then kubatura is not null and kubatura > 0 else kubatura is null end)
    and (case when tipas = 'elektromobilis' then baterija_kwh is not null and baterija_kwh > 0 else baterija_kwh is null end)
    and (case when tipas = 'dviratis' then elektrinis is not null else elektrinis is null end)
);
alter table public.transportas add constraint teigiama_paros_kaina check (kaina_parai > 0);
alter table public.rezervacijos add column uzklausos_id uuid;
create unique index rezervacijos_uzklausa on public.rezervacijos(kliento_id, uzklausos_id);

-- Korteles duomenys nesaugomi. Cia fiksuojamas tik testinio mokejimo rezultatas.
create table public.mokejimai (
    rezervacijos_id bigint primary key references public.rezervacijos(id),
    suma numeric(10,2) not null check (suma > 0),
    busena text not null default 'testinis' check (busena in ('testinis','atsauktas')),
    created_at timestamptz not null default now()
);
alter table public.mokejimai enable row level security;
revoke all on public.mokejimai from public, anon, authenticated;
grant select on public.mokejimai to authenticated;

-- Vardas paimamas registracijos metu, o administratoriaus teises suteikiamos atskirai.
create function private.sukurti_profili() returns trigger
language plpgsql security definer set search_path = '' as $$
begin
    insert into public.profiliai(id, vardas)
    values (new.id, left(coalesce(nullif(trim(new.raw_user_meta_data->>'vardas'),''), 'Klientas'),120))
    on conflict (id) do nothing;
    return new;
end;
$$;
revoke all on function private.sukurti_profili() from public, anon, authenticated;
create trigger auth_sukurti_nuomos_profili after insert on auth.users
    for each row execute function private.sukurti_profili();
insert into public.profiliai(id,vardas)
select id, left(coalesce(nullif(trim(raw_user_meta_data->>'vardas'),''),'Klientas'),120)
from auth.users on conflict (id) do nothing;

-- Role nustatoma duomenu bazeje, ne is kliento atsiusto vaidmens.
create function private.ar_admin() returns boolean language sql stable security invoker
set search_path = '' as $$
    select exists(select 1 from public.administratoriai where naudotojo_id = (select auth.uid()));
$$;
revoke all on function private.ar_admin() from public, anon, authenticated;
grant execute on function private.ar_admin() to authenticated;
create policy transportas_admin_skaitymas on public.transportas for select to authenticated
    using ((select private.ar_admin()));
create policy transportas_istorijos_skaitymas on public.transportas for select to authenticated
    using (exists(select 1 from public.rezervacijos r where r.transporto_id=transportas.id and r.kliento_id=(select auth.uid())));
create policy rezervacijos_admin_skaitymas on public.rezervacijos for select to authenticated
    using ((select private.ar_admin()));
create policy profiliai_admin_skaitymas on public.profiliai for select to authenticated
    using ((select private.ar_admin()));
create policy mokejimai_skaitymas on public.mokejimai for select to authenticated
    using (exists(select 1 from public.rezervacijos r where r.id=mokejimai.rezervacijos_id));

-- Kaina apskaiciuojama tiksliai, apvalinant iki cento.
create function private.nuomos_kaina(tipas text, para numeric, dienos integer)
returns numeric language sql immutable set search_path = '' as $$
    select round(case when tipas='motociklas' then (para+5)*dienos
                      when tipas='dviratis' and dienos>=3 then para*dienos*0.8
                      else para*dienos end,2);
$$;
revoke all on function private.nuomos_kaina(text,numeric,integer) from public, anon, authenticated;

-- Viesai rodomas tik laisvas aktyvus transportas, ne kitu klientu rezervacijos.
create function private.laisvas_transportas(p_pradzia date, p_pabaiga date)
returns setof public.transportas language plpgsql stable security definer set search_path = '' as $$
begin
    if p_pradzia is null or p_pabaiga is null or not isfinite(p_pradzia) or not isfinite(p_pabaiga)
       or p_pradzia < (now() at time zone 'Europe/Vilnius')::date or p_pabaiga <= p_pradzia
       or p_pabaiga > date '9999-12-31' then
        raise exception 'Neteisingas nuomos laikotarpis';
    end if;
    return query select t.* from public.transportas t
    where t.aktyvus and not exists (
        select 1 from public.rezervacijos r where r.transporto_id=t.id and r.busena='aktyvi'
        and r.pradzia<p_pabaiga and p_pradzia<r.pabaiga
    ) order by t.id;
end;
$$;
create function public.laisvas_transportas(p_pradzia date,p_pabaiga date)
returns setof public.transportas language sql stable security invoker set search_path = '' as $$
    select * from private.laisvas_transportas(p_pradzia,p_pabaiga);
$$;

-- Rezervacija ir mokejimas irasomi toje pacioje transakcijoje.
create function private.rezervuoti_demo(p_transporto_id bigint,p_pradzia date,p_pabaiga date,
    p_suma numeric,p_uzklausos_id uuid) returns jsonb
language plpgsql security definer set search_path = '' as $$
declare
    klientas uuid := auth.uid();
    t public.transportas%rowtype;
    r public.rezervacijos%rowtype;
    kaina numeric;
    siandien date := (now() at time zone 'Europe/Vilnius')::date;
begin
    if klientas is null or exists(select 1 from public.administratoriai where naudotojo_id=klientas) then
        raise exception 'Rezervuoti gali tik prisijunges klientas' using errcode='42501';
    end if;
    if p_uzklausos_id is null or p_suma is null or p_pradzia is null or p_pabaiga is null
       or not isfinite(p_pradzia) or not isfinite(p_pabaiga)
       or p_pradzia<siandien or p_pabaiga<=p_pradzia or p_pabaiga>date '9999-12-31' then
        raise exception 'Neteisingi rezervacijos duomenys';
    end if;
    -- Uzrakinama transporto eilute, kad tuo paciu metu jos neisjungtu administratorius.
    select * into t from public.transportas where id=p_transporto_id for update;
    if not found then raise exception 'Transportas nerastas'; end if;
    -- Pakartojus ta pacia uzklausa, antra rezervacija nesukuriama.
    select * into r from public.rezervacijos where kliento_id=klientas and uzklausos_id=p_uzklausos_id;
    if found then
        if r.transporto_id<>p_transporto_id or r.pradzia<>p_pradzia or r.pabaiga<>p_pabaiga or r.suma<>p_suma then
            raise exception 'Uzklausos ID jau panaudotas';
        end if;
        return jsonb_build_object('id',r.id,'suma',r.suma,'busena',r.busena);
    end if;
    if not t.aktyvus then raise exception 'Transportas neaktyvus'; end if;
    kaina := private.nuomos_kaina(t.tipas,t.kaina_parai,p_pabaiga-p_pradzia);
    if p_suma<>kaina then raise exception 'Kaina pasikeite. Atnaujinkite sarasa'; end if;
    if kaina>99999999.99 then raise exception 'Nuomos suma per didele'; end if;
    if exists(select 1 from public.rezervacijos where transporto_id=t.id and busena='aktyvi'
        and pradzia<p_pabaiga and p_pradzia<pabaiga) then
        raise exception 'Transportas tuo laikotarpiu uzimtas';
    end if;
    insert into public.rezervacijos(kliento_id,transporto_id,pradzia,pabaiga,suma,uzklausos_id)
    values(klientas,t.id,p_pradzia,p_pabaiga,kaina,p_uzklausos_id) returning * into r;
    insert into public.mokejimai(rezervacijos_id,suma) values(r.id,kaina);
    return jsonb_build_object('id',r.id,'suma',r.suma,'busena',r.busena);
end;
$$;
create function public.rezervuoti_demo(p_transporto_id bigint,p_pradzia date,p_pabaiga date,
    p_suma numeric,p_uzklausos_id uuid) returns jsonb
language sql security invoker set search_path = '' as $$
    select private.rezervuoti_demo(p_transporto_id,p_pradzia,p_pabaiga,p_suma,p_uzklausos_id);
$$;

create function private.atsaukti_rezervacija(p_id bigint) returns jsonb
language plpgsql security definer set search_path = '' as $$
declare
    klientas uuid := auth.uid();
    r public.rezervacijos%rowtype;
begin
    if klientas is null then raise exception 'Reikia prisijungti' using errcode='42501'; end if;
    select * into r from public.rezervacijos where id=p_id
        and (kliento_id=klientas or exists(select 1 from public.administratoriai where naudotojo_id=klientas))
        for update;
    if not found then raise exception 'Rezervacija nerasta arba nera teisiu' using errcode='42501'; end if;
    if r.busena<>'aktyvi' or r.pradzia<=(now() at time zone 'Europe/Vilnius')::date then
        raise exception 'Atsaukti galima tik busima rezervacija';
    end if;
    update public.rezervacijos set busena='atsaukta' where id=r.id;
    update public.mokejimai set busena='atsauktas' where rezervacijos_id=r.id;
    return jsonb_build_object('id',r.id,'busena','atsaukta');
end;
$$;
create function public.atsaukti_rezervacija(p_id bigint) returns jsonb language sql security invoker
set search_path = '' as $$ select private.atsaukti_rezervacija(p_id); $$;

-- Viena funkcija leidzia prideti arba koreguoti transporta. ID ir tipas nekeiciami.
create function private.saugoti_transporta(p_id bigint,p_tipas text,p_marke text,p_modelis text,
    p_kaina numeric,p_aktyvus boolean,p_vietos integer,p_kubatura integer,p_baterija integer,p_elektrinis boolean)
returns jsonb language plpgsql security definer set search_path = '' as $$
declare t public.transportas%rowtype;
begin
    if auth.uid() is null or not exists(select 1 from public.administratoriai where naudotojo_id=auth.uid()) then
        raise exception 'Reikalingos administratoriaus teises' using errcode='42501';
    end if;
    if p_kaina is null or p_kaina<=0 or p_kaina>99999999.99 or p_kaina<>round(p_kaina,2)
       or p_aktyvus is null or p_tipas is null or length(trim(coalesce(p_marke,''))) not between 1 and 120
       or length(trim(coalesce(p_modelis,''))) not between 1 and 120 then
        raise exception 'Neteisingi transporto duomenys';
    end if;
    if p_id is null then
        insert into public.transportas(tipas,marke,modelis,kaina_parai,aktyvus,vietos,kubatura,baterija_kwh,elektrinis)
        values(p_tipas,trim(p_marke),trim(p_modelis),p_kaina,p_aktyvus,p_vietos,p_kubatura,p_baterija,p_elektrinis)
        returning * into t;
    else
        select * into t from public.transportas where id=p_id for update;
        if not found then raise exception 'Transportas nerastas'; end if;
        if t.tipas<>p_tipas then raise exception 'Transporto tipo keisti negalima'; end if;
        if not p_aktyvus and exists(select 1 from public.rezervacijos where transporto_id=t.id
            and busena='aktyvi' and pabaiga>(now() at time zone 'Europe/Vilnius')::date) then
            raise exception 'Transportas dar turi aktyviu rezervaciju';
        end if;
        update public.transportas set marke=trim(p_marke),modelis=trim(p_modelis),kaina_parai=p_kaina,
            aktyvus=p_aktyvus,vietos=p_vietos,kubatura=p_kubatura,baterija_kwh=p_baterija,elektrinis=p_elektrinis
        where id=p_id returning * into t;
    end if;
    return jsonb_build_object('id',t.id);
end;
$$;
create function public.saugoti_transporta(p_id bigint,p_tipas text,p_marke text,p_modelis text,
    p_kaina numeric,p_aktyvus boolean,p_vietos integer,p_kubatura integer,p_baterija integer,p_elektrinis boolean)
returns jsonb language sql security invoker set search_path = '' as $$
    select private.saugoti_transporta(p_id,p_tipas,p_marke,p_modelis,p_kaina,p_aktyvus,
        p_vietos,p_kubatura,p_baterija,p_elektrinis);
$$;

-- Tik administratorius mato klientu el. pasta. Slaptazodziai niekur negrazinami.
create function private.klientu_sarasas() returns jsonb language plpgsql stable security definer set search_path = '' as $$
begin
    if auth.uid() is null or not exists(select 1 from public.administratoriai where naudotojo_id=auth.uid()) then
        raise exception 'Reikalingos administratoriaus teises' using errcode='42501';
    end if;
    return coalesce((select jsonb_agg(jsonb_build_object('id',u.id,'vardas',p.vardas,'email',u.email) order by p.vardas,u.id)
       from auth.users u join public.profiliai p on p.id=u.id
       where not exists(select 1 from public.administratoriai a where a.naudotojo_id=u.id)), '[]'::jsonb);
end;
$$;
create function public.klientu_sarasas() returns jsonb language sql stable security invoker
set search_path = '' as $$ select private.klientu_sarasas(); $$;

-- Ataskaitos intervalas taip pat yra [pradzia, pabaiga).
create function public.nuomos_ataskaita(p_pradzia date,p_pabaiga date) returns jsonb
language plpgsql stable security invoker set search_path = '' as $$
declare ats jsonb;
begin
    if auth.uid() is null or not private.ar_admin() then
        raise exception 'Reikalingos administratoriaus teises' using errcode='42501';
    end if;
    if p_pradzia is null or p_pabaiga is null or not isfinite(p_pradzia) or not isfinite(p_pabaiga)
       or p_pabaiga<=p_pradzia or p_pabaiga>date '9999-12-31' or p_pradzia<date '0001-01-01' then
        raise exception 'Neteisingas ataskaitos laikotarpis';
    end if;
    select jsonb_build_object('visos',count(*),'neatsauktos',count(*) filter(where busena='aktyvi'),
        'atsauktos',count(*) filter(where busena='atsaukta'),
        'suma',coalesce(sum(suma) filter(where busena='aktyvi'),0))
    into ats from public.rezervacijos where pradzia>=p_pradzia and pradzia<p_pabaiga;
    return ats || jsonb_build_object('uzimtumas',coalesce((
        select jsonb_agg(jsonb_build_object('id',t.id,'transportas',t.marke||' '||t.modelis,'dienos',x.dienos) order by t.id)
        from public.transportas t join (
            select transporto_id,sum(least(pabaiga,p_pabaiga)-greatest(pradzia,p_pradzia)) dienos
            from public.rezervacijos where busena='aktyvi' and pradzia<p_pabaiga and p_pradzia<pabaiga
            group by transporto_id
        ) x on x.transporto_id=t.id
    ),'[]'::jsonb));
end;
$$;

-- Atskiri leidimai kiekvienai REST funkcijai. Privati schema nera Data API sarase.
revoke all on function private.laisvas_transportas(date,date), public.laisvas_transportas(date,date)
    from public, anon, authenticated;
grant execute on function private.laisvas_transportas(date,date), public.laisvas_transportas(date,date)
    to anon, authenticated;
revoke all on function
    private.rezervuoti_demo(bigint,date,date,numeric,uuid),public.rezervuoti_demo(bigint,date,date,numeric,uuid),
    private.atsaukti_rezervacija(bigint),public.atsaukti_rezervacija(bigint),
    private.saugoti_transporta(bigint,text,text,text,numeric,boolean,integer,integer,integer,boolean),
    public.saugoti_transporta(bigint,text,text,text,numeric,boolean,integer,integer,integer,boolean),
    private.klientu_sarasas(),public.klientu_sarasas(),public.nuomos_ataskaita(date,date)
    from public, anon, authenticated;
grant execute on function
    private.rezervuoti_demo(bigint,date,date,numeric,uuid),public.rezervuoti_demo(bigint,date,date,numeric,uuid),
    private.atsaukti_rezervacija(bigint),public.atsaukti_rezervacija(bigint),
    private.saugoti_transporta(bigint,text,text,text,numeric,boolean,integer,integer,integer,boolean),
    public.saugoti_transporta(bigint,text,text,text,numeric,boolean,integer,integer,integer,boolean),
    private.klientu_sarasas(),public.klientu_sarasas(),public.nuomos_ataskaita(date,date)
    to authenticated;
