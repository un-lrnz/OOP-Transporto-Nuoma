#pragma once

/** @brief Sasaja, skirta nuomos kainai apskaiciuoti. */
class INuomojamas
{
public:
    /**
     * @brief Apskaiciuoja nuomos kaina nurodytam dienu skaiciui.
     * @param dienos Teigiamas nuomos dienu skaicius.
     * @return Nuomos kaina eurais.
     */
    virtual double apskaiciuotiKaina(int dienos) const = 0;
    virtual ~INuomojamas() = default;
};
