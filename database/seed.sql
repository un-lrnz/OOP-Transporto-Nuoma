-- Pradiniai duomenys programos demonstracijai.
-- Failas naudojamas tik jei siu transporto priemoniu dar nera.

insert into public.transportas (tipas, marke, modelis, kaina_parai)
select p.tipas, p.marke, p.modelis, p.kaina_parai
from (values
 ('automobilis','Toyota','Corolla',35.00::numeric),
 ('elektromobilis','Tesla','Model 3',65.00::numeric),
 ('motociklas','Honda','CB500',29.00::numeric),
 ('dviratis','Cube','Aim',9.00::numeric)
) as p(tipas,marke,modelis,kaina_parai)
where not exists (
 select 1 from public.transportas t
 where t.tipas=p.tipas and t.marke=p.marke and t.modelis=p.modelis
);
