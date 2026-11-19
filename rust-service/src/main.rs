use std::collections::HashMap;

use tonic::{transport::Server, Request, Response, Status};
use tracing::{info, warn};

pub mod ejm {
    tonic::include_proto!("ejm");
}

use ejm::grafico_service_server::{GraficoService, GraficoServiceServer};
use ejm::prospeccao_service_server::{ProspeccaoService, ProspeccaoServiceServer};
use ejm::*;

/// Áreas de atuação da EJ e palavras-chave associadas.
const AREAS: &[(&str, &[&str])] = &[
    (
        "silvicultura",
        &[
            "floresta",
            "florestal",
            "silvicultura",
            "reflorestamento",
            "eucalipto",
            "pinus",
            "nascente",
            "manejo",
            "fsc",
            "madeira",
            "serraria",
            "mata",
        ],
    ),
    (
        "sistemas_inteligentes",
        &[
            "sistema",
            "software",
            "iot",
            "sensor",
            "automação",
            "automacao",
            "aplicativo",
            "dados",
            "dashboard",
            "api",
            "monitoramento",
            "irrigação",
            "irrigacao",
        ],
    ),
    (
        "agroindustria",
        &[
            "agroindústria",
            "agroindustria",
            "processamento",
            "alimento",
            "leite",
            "cana",
            "solo",
            "adubação",
            "adubacao",
            "qualidade",
            "cadeia",
            "frio",
        ],
    ),
    (
        "mecanizacao",
        &[
            "máquina",
            "maquina",
            "mecanização",
            "mecanizacao",
            "trator",
            "implemento",
            "logística",
            "logistica",
            "manutenção",
            "manutencao",
            "oficina",
            "colheita",
        ],
    ),
];

/// Palavras comuns que não ajudam a classificar o documento.
const STOPWORDS: &[&str] = &[
    "a", "o", "as", "os", "de", "da", "do", "das", "dos", "e", "em", "na", "no", "nas", "nos",
    "para", "por", "com", "sem", "um", "uma", "que", "se", "ao", "aos", "à", "às", "the", "of",
    "and", "to", "in",
];

/// Normaliza um texto: minúsculas e apenas letras/números/espaços.
fn normalizar(texto: &str) -> String {
    texto
        .to_lowercase()
        .chars()
        .map(|c| {
            if c.is_alphanumeric() || c.is_whitespace() {
                c
            } else {
                ' '
            }
        })
        .collect()
}

fn tokens(texto: &str) -> Vec<String> {
    normalizar(texto)
        .split_whitespace()
        .filter(|t| t.len() > 2 && !STOPWORDS.contains(t))
        .map(str::to_string)
        .collect()
}

/// Conta as áreas citadas no texto, com peso pela quantidade de termos.
/// A comparação é feita por palavra/frase inteira (não por substring), para
/// evitar que "mata" case dentro de "tomate" ou "floresta" dentro de
/// "reflorestamento".
fn pontuar_areas(texto: &str) -> HashMap<&'static str, f64> {
    let normalizado: String = normalizar(texto)
        .split_whitespace()
        .collect::<Vec<_>>()
        .join(" ");
    let alvo = format!(" {} ", normalizado);
    let mut scores: HashMap<&'static str, f64> = HashMap::new();

    for (area, termos) in AREAS {
        let mut ocorrencias = 0u32;
        for termo in *termos {
            let termo = normalizar(termo);
            let termo = termo.trim();
            if !termo.is_empty() {
                ocorrencias += alvo.matches(&format!(" {} ", termo)).count() as u32;
            }
        }
        if ocorrencias > 0 {
            scores.insert(area, ocorrencias as f64);
        }
    }

    scores
}

/// Extrai os termos mais frequentes do texto (excluindo stopwords).
fn palavras_frequentes(texto: &str, limite: usize) -> Vec<String> {
    let mut contagem: HashMap<String, usize> = HashMap::new();
    for token in tokens(texto) {
        *contagem.entry(token).or_insert(0) += 1;
    }

    let mut pares: Vec<(String, usize)> = contagem.into_iter().collect();
    pares.sort_by(|a, b| b.1.cmp(&a.1).then_with(|| a.0.cmp(&b.0)));
    pares
        .into_iter()
        .take(limite)
        .map(|(palavra, _)| palavra)
        .collect()
}

/// Heurística de confiança: quanto mais texto e mais áreas identificadas,
/// maior a confiança. Não é um modelo de ML — é apenas um indicador de
/// cobertura da análise por palavras-chave.
fn confianca(num_palavras: usize, num_areas: usize) -> f64 {
    let cobertura = (num_palavras as f64 / 200.0).min(1.0);
    let diversidade = (num_areas as f64 / AREAS.len() as f64).min(1.0);
    ((cobertura * 0.5) + (diversidade * 0.5)).clamp(0.0, 1.0)
}

#[derive(Default)]
pub struct ProspeccaoServiceImpl;

#[tonic::async_trait]
impl ProspeccaoService for ProspeccaoServiceImpl {
    async fn analisar_documentos(
        &self,
        request: Request<AnalisarRequest>,
    ) -> Result<Response<AnalisarResponse>, Status> {
        let req = request.into_inner();

        if req.documentos.is_empty() {
            return Err(Status::invalid_argument(
                "nenhum documento enviado para análise",
            ));
        }

        let texto = req.documentos.join(" ");
        let num_palavras = tokens(&texto).len();
        let scores = pontuar_areas(&texto);

        let mut areas: Vec<(&str, f64)> = scores.into_iter().collect();
        areas.sort_by(|a, b| b.1.partial_cmp(&a.1).unwrap_or(std::cmp::Ordering::Equal));

        let tags: Vec<String> = areas
            .iter()
            .take(5)
            .map(|(area, _)| area.to_string())
            .collect();

        let resumo = format!(
            "{} documento(s), {} palavra(s) analisada(s); áreas detectadas: {}",
            req.documentos.len(),
            num_palavras,
            if tags.is_empty() {
                "nenhuma".to_string()
            } else {
                tags.join(", ")
            }
        );

        info!(cliente_id = %req.cliente_id, documentos = req.documentos.len(), "análise concluída");

        Ok(Response::new(AnalisarResponse {
            confianca: confianca(num_palavras, tags.len()),
            tags,
            resumo,
        }))
    }

    async fn rastrear_empresa(
        &self,
        request: Request<RastrearRequest>,
    ) -> Result<Response<RastrearResponse>, Status> {
        let req = request.into_inner();

        if req.empresa_nome.trim().is_empty() {
            return Err(Status::invalid_argument("empresa_nome é obrigatório"));
        }

        // Rastreamento de notícias exige acesso à internet/coletor externo,
        // que ainda não foi implementado. Retornar dados fictícios esconderia
        // essa limitação do usuário.
        warn!(empresa = %req.empresa_nome, "rastreamento externo não implementado");

        Ok(Response::new(RastrearResponse {
            empresa_nome: req.empresa_nome,
            noticias: Vec::new(),
            periodo_contrato: String::new(),
            status: "nao_implementado".to_string(),
        }))
    }

    async fn gerar_tags(
        &self,
        request: Request<TagsRequest>,
    ) -> Result<Response<TagsResponse>, Status> {
        let req = request.into_inner();

        if req.texto.trim().is_empty() {
            return Err(Status::invalid_argument("texto é obrigatório"));
        }

        let scores = pontuar_areas(&req.texto);
        let mut tags: Vec<String> = scores.keys().map(|area| area.to_string()).collect();
        tags.sort();

        // Se nenhuma área foi identificada, ao menos devolve os termos mais
        // frequentes para a diretoria usar como tags manuais.
        if tags.is_empty() {
            tags = palavras_frequentes(&req.texto, 5);
        }

        Ok(Response::new(TagsResponse {
            tags,
            scores: scores
                .into_iter()
                .map(|(area, peso)| (area.to_string(), peso))
                .collect(),
        }))
    }
}

#[derive(Default)]
pub struct GraficoServiceImpl;

#[tonic::async_trait]
impl GraficoService for GraficoServiceImpl {
    async fn gerar_dados_financeiros(
        &self,
        _request: Request<DadosFinanceirosRequest>,
    ) -> Result<Response<DadosFinanceirosResponse>, Status> {
        Err(Status::unimplemented(
            "agregação financeira é feita pelo Rails (Api::V1::DashboardController)",
        ))
    }

    async fn gerar_dados_projetos(
        &self,
        _request: Request<DadosProjetosRequest>,
    ) -> Result<Response<DadosProjetosResponse>, Status> {
        Err(Status::unimplemented(
            "agregação de projetos é feita pelo Rails (Api::V1::DashboardController)",
        ))
    }
}

#[tokio::main]
async fn main() -> Result<(), Box<dyn std::error::Error>> {
    tracing_subscriber::fmt()
        .with_env_filter(
            tracing_subscriber::EnvFilter::try_from_default_env()
                .unwrap_or_else(|_| "ejm_rust_service=info".into()),
        )
        .init();

    let addr = std::env::var("EJM_GRPC_ADDR")
        .unwrap_or_else(|_| "[::1]:50051".to_string())
        .parse()?;

    info!(%addr, "serviço gRPC do EJM iniciado");

    let prospeccao = ProspeccaoServiceImpl::default();
    let grafico = GraficoServiceImpl::default();

    Server::builder()
        .add_service(ProspeccaoServiceServer::new(prospeccao))
        .add_service(GraficoServiceServer::new(grafico))
        .serve_with_shutdown(addr, async {
            let _ = tokio::signal::ctrl_c().await;
            info!("encerrando");
        })
        .await?;

    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn normaliza_acentos_e_pontuacao() {
        assert_eq!(normalizar("Irrigação, AUTOMAÇÃO!"), "irrigação  automação ");
    }

    #[test]
    fn identifica_area_por_palavra_chave() {
        let scores = pontuar_areas("Projeto de reflorestamento e manejo florestal com eucalipto");
        assert_eq!(scores.get("silvicultura").copied(), Some(4.0));
        assert!(!scores.contains_key("mecanizacao"));
    }

    #[test]
    fn identifica_multiplas_areas() {
        let scores = pontuar_areas("Automação da linha de processamento de leite com sensores");
        assert!(scores.contains_key("sistemas_inteligentes"));
        assert!(scores.contains_key("agroindustria"));
    }

    #[test]
    fn ignora_stopwords_na_frequencia() {
        let palavras = palavras_frequentes("o projeto de projeto para projeto", 3);
        assert_eq!(palavras.first().map(String::as_str), Some("projeto"));
        assert!(!palavras.iter().any(|p| p == "para"));
    }

    #[test]
    fn confianca_cresce_com_cobertura() {
        assert!(confianca(500, 4) > confianca(10, 1));
        assert!((0.0..=1.0).contains(&confianca(1000, 10)));
    }

    #[test]
    fn tags_vazias_caem_para_palavras_frequentes() {
        let tags = palavras_frequentes("contrato contrato contrato reunião", 5);
        assert_eq!(tags.first().map(String::as_str), Some("contrato"));
    }
}
