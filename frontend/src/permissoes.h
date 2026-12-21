#ifndef PERMISSOES_H
#define PERMISSOES_H

#include <QString>

// Regras de cargo espelhadas do backend (Diretoria#admin?, etc.).
// Mantidas em um único lugar para a UI não divergir entre as telas.
namespace Permissoes {

inline bool administrar(const QString &cargo)
{
    return cargo == "Presidente" || cargo == "Vice-Presidente";
}

inline bool gerenciarProjetos(const QString &cargo)
{
    return administrar(cargo) || cargo == "Diretor-Comercial" || cargo == "Diretor-Tecnico";
}

inline bool gerenciarFinanceiro(const QString &cargo)
{
    return administrar(cargo) || cargo == "Diretor-Financeiro" || cargo == "Diretor-Administrativo";
}

inline bool cadastrarPessoas(const QString &cargo)
{
    return administrar(cargo) || cargo == "Diretor-Academico" || cargo == "Diretor-Administrativo";
}

} // namespace Permissoes

#endif // PERMISSOES_H
