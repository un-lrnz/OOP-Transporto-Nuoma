-- Sustabdyta nuoma vis dar uzima vieta kalendoriuje.
alter table public.rezervacijos add column sustabdyta boolean not null default false;

create table public.pagalba (
    id bigint generated always as identity primary key,
    klientas uuid not null references public.profiliai(id) on delete cascade,
    zinute text not null check (length(zinute) between 1 and 2000),
    laikas timestamptz not null default now()
);
alter table public.pagalba enable row level security;
revoke all on public.pagalba from public, anon, authenticated;
grant select on public.pagalba to authenticated;
create policy pagalba_admin on public.pagalba for select to authenticated
    using ((select private.ar_admin()));

-- Siuntejo id paimame is sesijos, jo klientas neiveda.
create function private.siusti_pagalba(p_tekstas text) returns jsonb
language plpgsql security definer set search_path='' as $$
declare nr bigint;
begin
    if auth.uid() is null or private.ar_admin() or p_tekstas is null
       or p_tekstas !~ '[^[:space:]]' then raise exception 'Netinkama zinute'; end if;
    insert into public.pagalba(klientas,zinute) values(auth.uid(),btrim(p_tekstas)) returning id into nr;
    return jsonb_build_object('id',nr);
end $$;
create function public.siusti_pagalba(p_tekstas text) returns jsonb
language sql security invoker set search_path='' as $$
    select private.siusti_pagalba(p_tekstas);
$$;

create function private.stabdyti_nuoma(p_id bigint,p_stabdyti boolean) returns jsonb
language plpgsql security definer set search_path='' as $$
begin
    if not private.ar_admin() then raise exception 'Tik administratoriui'; end if;
    update public.rezervacijos set sustabdyta=p_stabdyti
    where id=p_id and busena='aktyvi' and pabaiga>(now() at time zone 'Europe/Vilnius')::date
      and sustabdyta<>p_stabdyti;
    if not found then raise exception 'Patikrinkite rezervacijos busena'; end if;
    return jsonb_build_object('id',p_id,'sustabdyta',p_stabdyti);
end $$;
create function public.stabdyti_nuoma(p_id bigint,p_stabdyti boolean) returns jsonb
language sql security invoker set search_path='' as $$
    select private.stabdyti_nuoma(p_id,p_stabdyti);
$$;
revoke all on function private.siusti_pagalba(text), public.siusti_pagalba(text),
    private.stabdyti_nuoma(bigint,boolean), public.stabdyti_nuoma(bigint,boolean) from public,anon;
grant execute on function private.siusti_pagalba(text), public.siusti_pagalba(text),
    private.stabdyti_nuoma(bigint,boolean), public.stabdyti_nuoma(bigint,boolean) to authenticated;
