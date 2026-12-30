#include "Automobilis.hpp"
#include "Dviratis.hpp"
#include "Elektromobilis.hpp"
#include "Motociklas.hpp"
#include <iomanip>
#include <iostream>
#include <memory>
#include <vector>

int main() {
    // Pirma demonstracija veikia ir be duomenu bazes; tai dar ne UC1-UC12 realizacija.
    std::vector<std::unique_ptr<Transportas>> transportas;
    transportas.push_back(std::make_unique<Automobilis>(1, "Toyota", "Corolla", 35, 5));
    transportas.push_back(std::make_unique<Elektromobilis>(2, "Tesla", "Model 3", 65, 5, 60));
    transportas.push_back(std::make_unique<Motociklas>(3, "Honda", "CB500", 29, 500));
    transportas.push_back(std::make_unique<Dviratis>(4, "Cube", "Aim", 9));
    std::cout << "TRANSPORTO NUOMOS SISTEMA - OOP DEMO\n";
    std::cout << std::fixed << std::setprecision(2);
    for (const auto& t : transportas) {
        std::cout << t->id() << ". " << t->tipas() << " " << t->marke() << " " << t->modelis()
                  << " | para: " << t->kainaParai() << " EUR"
                  << " | 3 dienos: " << t->apskaiciuotiKaina(3) << " EUR\n";
    }
    return 0;
}
