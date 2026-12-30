-- Testai su laikinais naudotojais ir transportu. Pabaigoje viskas atsaukiama.
begin;
do $$
begin
    if private.nuomos_kaina('automobilis',35,3)<>105
       or private.nuomos_kaina('elektromobilis',65,3)<>195
       or private.nuomos_kaina('motociklas',29,3)<>102
       or private.nuomos_kaina('dviratis',1.01,3)<>2.42
    then raise exception 'Transporto kainodaros klaida'; end if;
end $$;
insert into auth.users(id,email,raw_user_meta_data)
values
 ('2cfb1141-c6b9-4aea-9f4b-d8d832d5bd51','nuoma-test-a@example.invalid','{"vardas":"Testas A"}'),
 ('2cfb1141-c6b9-4aea-9f4b-d8d832d5bd52','nuoma-test-b@example.invalid','{"vardas":"Testas B"}'),
 ('2cfb1141-c6b9-4aea-9f4b-d8d832d5bd53','nuoma-test-admin@example.invalid','{"vardas":"Testas admin"}');
insert into public.administratoriai(naudotojo_id) values ('2cfb1141-c6b9-4aea-9f4b-d8d832d5bd53');
select set_config('request.jwt.claim.sub','2cfb1141-c6b9-4aea-9f4b-d8d832d5bd53',true);
set local role authenticated;
select set_config('nuoma.test.transport',public.saugoti_transporta(null,'dviratis','Testinis','Dviratis',10,true,null,null,null,false)->>'id',true);
select set_config('request.jwt.claim.sub','2cfb1141-c6b9-4aea-9f4b-d8d832d5bd51',true);
do $$
declare
    t bigint := current_setting('nuoma.test.transport')::bigint;
    d date := (now() at time zone 'Europe/Vilnius')::date + 5;
    u uuid := '2cfb1141-c6b9-4aea-9f4b-d8d832d5bd54';
    r jsonb;
    kitas jsonb;
    atmesta boolean;
begin
    if not exists(select 1 from public.profiliai where vardas='Testas A') then raise exception 'Profilis nesukurtas'; end if;
    if (select count(*) from public.profiliai)<>1 then raise exception 'RLS profiliu klaida'; end if;
    r := public.rezervuoti_demo(t,d,d+3,24,u);
    perform set_config('nuoma.test.r',r->>'id',true);
    if r->>'suma'<>'24.00' and (r->>'suma')::numeric<>24 then raise exception 'Kainos klaida'; end if;
    if r<>public.rezervuoti_demo(t,d,d+3,24,u) then raise exception 'Pakartojimo klaida'; end if;
    if (select count(*) from public.mokejimai where rezervacijos_id=(r->>'id')::bigint and suma=24 and busena='testinis')<>1 then
        raise exception 'Mokejimo klaida';
    end if;
    if exists(select 1 from public.laisvas_transportas(d,d+3) where id=t) then raise exception 'Uzimtumo klaida'; end if;
    if not exists(select 1 from public.laisvas_transportas(d+3,d+4) where id=t) then raise exception 'Intervalo pabaigos klaida'; end if;
    atmesta:=false;
    begin
        perform public.rezervuoti_demo(t,d+1,d+2,10,gen_random_uuid());
    exception when raise_exception then atmesta:=true;
    end;
    if not atmesta then raise exception 'Leista persidengianti rezervacija'; end if;
    atmesta:=false;
    begin
        perform public.rezervuoti_demo(t,d+3,d+4,1,gen_random_uuid());
    exception when raise_exception then atmesta:=true;
    end;
    if not atmesta then raise exception 'Leista pakeisti kaina'; end if;
    atmesta:=false;
    begin
        perform public.saugoti_transporta(null,'dviratis','A','B',10,true,null,null,null,false);
    exception when insufficient_privilege then atmesta:=true;
    end;
    if not atmesta then raise exception 'Klientui leistas administravimas'; end if;
    atmesta:=false;
    begin
        insert into public.rezervacijos(kliento_id,transporto_id,pradzia,pabaiga,suma)
        values(auth.uid(),t,d+3,d+4,1);
    exception when insufficient_privilege then atmesta:=true;
    end;
    if not atmesta then raise exception 'Leistas tiesioginis rezervacijos rasymas'; end if;
    atmesta:=false;
    begin
        perform public.klientu_sarasas();
    exception when insufficient_privilege then atmesta:=true;
    end;
    if not atmesta then raise exception 'Klientui leistas klientu sarasas'; end if;
    kitas:=public.rezervuoti_demo(t,d+3,d+4,10,gen_random_uuid());
    perform public.atsaukti_rezervacija((kitas->>'id')::bigint);
    if not exists(select 1 from public.laisvas_transportas(d+3,d+4) where id=t) then
        raise exception 'Atsaukta rezervacija vis dar uzima transporta';
    end if;
    atmesta:=false;
    begin
        perform public.atsaukti_rezervacija((kitas->>'id')::bigint);
    exception when raise_exception then atmesta:=true;
    end;
    if not atmesta then raise exception 'Leista atsaukti antra karta'; end if;
    atmesta:=false;
    begin
        perform public.rezervuoti_demo(t,d-6,d-5,10,gen_random_uuid());
    exception when raise_exception then atmesta:=true;
    end;
    if not atmesta then raise exception 'Leista rezervacija praeityje'; end if;
end $$;
select set_config('request.jwt.claim.sub','2cfb1141-c6b9-4aea-9f4b-d8d832d5bd52',true);
do $$
declare atmesta boolean:=false;
begin
    if exists(select 1 from public.rezervacijos where id=current_setting('nuoma.test.r')::bigint)
        or exists(select 1 from public.mokejimai where rezervacijos_id=current_setting('nuoma.test.r')::bigint)
    then raise exception 'Kito kliento informacija matoma'; end if;
    begin perform public.atsaukti_rezervacija(current_setting('nuoma.test.r')::bigint);
    exception when insufficient_privilege then atmesta:=true;
    end;
    if not atmesta then raise exception 'Leista atsaukti kito kliento rezervacija'; end if;
end $$;
select set_config('request.jwt.claim.sub','2cfb1141-c6b9-4aea-9f4b-d8d832d5bd53',true);
do $$
declare
    t bigint := current_setting('nuoma.test.transport')::bigint;
    r bigint := current_setting('nuoma.test.r')::bigint;
    d date := (now() at time zone 'Europe/Vilnius')::date+5;
    atmesta boolean:=false;
    a jsonb;
begin
    if not exists(select 1 from public.rezervacijos where id=r) then raise exception 'Admin nemato rezervacijos'; end if;
    begin perform public.saugoti_transporta(t,'dviratis','Testinis','Dviratis',10,false,null,null,null,false);
    exception when raise_exception then atmesta:=true;
    end;
    if not atmesta then raise exception 'Leista isjungti uzimta transporta'; end if;
    atmesta:=false;
    begin perform public.rezervuoti_demo(t,d+5,d+6,10,gen_random_uuid());
    exception when insufficient_privilege then atmesta:=true;
    end;
    if not atmesta then raise exception 'Administratoriui leista rezervuoti'; end if;
    atmesta:=false;
    begin perform public.saugoti_transporta(t,'motociklas','Testinis','Dviratis',10,true,null,500,null,null);
    exception when raise_exception then atmesta:=true;
    end;
    if not atmesta then raise exception 'Leista pakeisti transporto tipa'; end if;
    perform public.saugoti_transporta(t,'dviratis','Testinis','Dviratis',12,true,null,null,null,false);
    if (select suma from public.rezervacijos where id=r)<>24 then raise exception 'Istorine suma pasikeite'; end if;
    a:=public.nuomos_ataskaita(d,d+3);
    if (a->>'suma')::numeric<24 or (a->>'neatsauktos')::int<1 then raise exception 'Ataskaitos klaida'; end if;
    if not exists(select 1 from jsonb_array_elements(a->'uzimtumas') x where (x->>'id')::bigint=t and (x->>'dienos')::int=3)
    then raise exception 'Ataskaitos uzimtumo klaida'; end if;
    if not exists(select 1 from jsonb_array_elements(public.klientu_sarasas()) x where x->>'email'='nuoma-test-a@example.invalid') then
        raise exception 'Admin nemato kliento';
    end if;
    perform public.atsaukti_rezervacija(r);
    if not exists(select 1 from public.mokejimai where rezervacijos_id=r and busena='atsauktas') then raise exception 'Atsaukimo klaida'; end if;
    perform public.saugoti_transporta(t,'dviratis','Testinis','Dviratis',11,false,null,null,null,false);
    if exists(select 1 from public.laisvas_transportas(d,d+3) where id=t) then raise exception 'Neaktyvus transportas matomas'; end if;
end $$;
reset role;
rollback;
select 'OK: profiliai, kaina, rezervacija, mokejimas, pakartojimas, RLS, uzimtumas, administravimas, ataskaita ir atsaukimas' as rezultatas;
