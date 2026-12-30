-- Sujungiamos persidengiancios skaitymo politikos. Leidimai lieka tokie patys.
alter policy profilis_savo_skaitymas on public.profiliai
    using (id=(select auth.uid()) or (select private.ar_admin()));
drop policy profiliai_admin_skaitymas on public.profiliai;
alter policy rezervacijos_savo_skaitymas on public.rezervacijos
    using (kliento_id=(select auth.uid()) or (select private.ar_admin()));
drop policy rezervacijos_admin_skaitymas on public.rezervacijos;
alter policy transporto_viesas_skaitymas on public.transportas to anon using (aktyvus=true);
alter policy transportas_admin_skaitymas on public.transportas
    using (aktyvus=true or (select private.ar_admin()) or exists (
        select 1 from public.rezervacijos r where r.transporto_id=transportas.id and r.kliento_id=(select auth.uid())
    ));
drop policy transportas_istorijos_skaitymas on public.transportas;
