puts "Criando áreas de atuação..."

silvicultura = AreaAtuacao.find_or_create_by!(nome: "Silvicultura") do |a|
  a.descricao = "Consultoria em manejo florestal, reflorestamento e sustentabilidade ambiental"
end

sistemas = AreaAtuacao.find_or_create_by!(nome: "Sistemas Inteligentes") do |a|
  a.descricao = "Desenvolvimento de sistemas de automação, IoT e soluções inteligentes"
end

agro = AreaAtuacao.find_or_create_by!(nome: "Agroindústria") do |a|
  a.descricao = "Consultoria em processamento agroindustrial, cadeia produtiva e qualidade"
end

mecanizacao = AreaAtuacao.find_or_create_by!(nome: "Mecanização") do |a|
  a.descricao = "Consultoria em maquinário agrícola, manutenção e otimização de processos"
end

puts "Áreas criadas: #{AreaAtuacao.count}"

puts "Criando membros da diretoria..."

presidente = Diretoria.find_or_create_by!(ra: "2024001") do |d|
  d.nome = "Ana Beatriz Silva"
  d.curso = "Gestão Empresarial"
  d.cargo = "Presidente"
  d.idade = 22
  d.senha = "123456"
end

vice = Diretoria.find_or_create_by!(ra: "2024002") do |d|
  d.nome = "Carlos Eduardo Santos"
  d.curso = "Sistemas Inteligentes"
  d.cargo = "Vice-Presidente"
  d.idade = 21
  d.senha = "123456"
end

Diretoria.find_or_create_by!(ra: "2024003") do |d|
  d.nome = "Maria Fernanda Costa"
  d.curso = "Gestão Empresarial"
  d.cargo = "Diretor-Financeiro"
  d.idade = 21
  d.senha = "123456"
end

Diretoria.find_or_create_by!(ra: "2024004") do |d|
  d.nome = "Pedro Henrique Lima"
  d.curso = "Tecnólogo em Silvicultura"
  d.cargo = "Diretor-Tecnico"
  d.idade = 22
  d.senha = "123456"
end

Diretoria.find_or_create_by!(ra: "2024005") do |d|
  d.nome = "Juliana Ferreira"
  d.curso = "Agroindústria"
  d.cargo = "Diretor-Comercial"
  d.idade = 20
  d.senha = "123456"
end

puts "Diretoria criada: #{Diretoria.count}"

puts "Criando colaboradores..."

colaboradores = [
  { nome: "Lucas Oliveira", ra: "2025001", curso: "Sistemas Inteligentes", periodo: 4, skills: "Python, React, PostgreSQL", horas_aacc: 120 },
  { nome: "Mariana Souza", ra: "2025002", curso: "Tecnólogo em Silvicultura", periodo: 3, skills: "R, GIS, Análise de Dados", horas_aacc: 80 },
  { nome: "Rafael Pereira", ra: "2025003", curso: "Gestão Empresarial", periodo: 5, skills: "Lean, Six Sigma, Excel", horas_aacc: 200 },
  { nome: "Camila Rodrigues", ra: "2025004", curso: "Gestão Empresarial", periodo: 4, skills: "Marketing, Social Media, Canva", horas_aacc: 60 },
  { nome: "Thiago Almeida", ra: "2025005", curso: "Sistemas Inteligentes", periodo: 3, skills: "Java, Spring Boot, Docker", horas_aacc: 150 },
  { nome: "Isabela Martins", ra: "2025006", curso: "Tecnólogo em Silvicultura", periodo: 2, skills: "AutoCAD, SketchUp, Floresta", horas_aacc: 40 },
  { nome: "Gabriel Araújo", ra: "2025007", curso: "Mecanização", periodo: 4, skills: "Logística, SCADA, PLC", horas_aacc: 300 },
  { nome: "Ana Carolina Ribeiro", ra: "2025008", curso: "Agroindústria", periodo: 3, skills: "Contabilidade, Financeiro, TOTVS", horas_aacc: 100 },
  { nome: "Felipe Santos", ra: "2025009", curso: "Sistemas Inteligentes", periodo: 5, skills: "Machine Learning, TensorFlow, Python", horas_aacc: 250 },
  { nome: "Larissa Lima", ra: "2025010", curso: "Tecnólogo em Silvicultura", periodo: 4, skills: "Sustentabilidade, Certificações, Floresta", horas_aacc: 90 },
]

colaboradores.each do |attrs|
  Colaborador.find_or_create_by!(ra: attrs[:ra]) do |c|
    c.nome = attrs[:nome]
    c.curso = attrs[:curso]
    c.periodo = attrs[:periodo]
    c.skills = attrs[:skills]
    c.horas_aacc = attrs[:horas_aacc]
    c.ativo = true
  end
end

puts "Colaboradores criados: #{Colaborador.count}"

puts "Criando clientes..."

clientes_data = [
  { razao_social: "Fazenda Boa Vista Agrícola LTDA", cnpj: "12.345.678/0001-90", telefone: "(15) 3456-7890", email: "contato@boavista.com.br", endereco: "Rod. SP-280, km 120 - Capão Bonito", contato_responsavel: "João Paulo Mendes" },
  { razao_social: "Cooperativa dos Produtores de Capão Bonito", cnpj: "23.456.789/0001-01", telefone: "(15) 3456-1234", email: "coop@capaobonito.coop.br", endereco: "Av. Brasil, 500 - Centro", contato_responsavel: "Roberto Carlos Silva" },
  { razao_social: "Serraria Taperussuaba LTDA", cnpj: "34.567.890/0001-12", telefone: "(15) 3456-5678", email: "vendas@taperussuaba.com.br", endereco: "Estrada Municipal, 800 - Taperussuaba", contato_responsavel: "Marcos Antônio Vieira" },
  { razao_social: "Grupo Florestal São Paulo S.A.", cnpj: "45.678.901/0001-23", telefone: "(11) 3456-9012", email: "projetos@grupoflorestalsp.com.br", endereco: "Av. Paulista, 1000 - São Paulo", contato_responsavel: "Patricia Duarte" },
  { razao_social: "Agropecuária Capão Bonito ME", cnpj: "56.789.012/0001-34", telefone: "(15) 3456-3456", email: "contato@agropecuariacb.com.br", endereco: "Rua das Palmeiras, 150 - Jardim América", contato_responsavel: "Fernanda Oliveira" },
]

clientes_data.each do |attrs|
  Cliente.find_or_create_by!(cnpj: attrs[:cnpj]) do |c|
    c.razao_social = attrs[:razao_social]
    c.telefone = attrs[:telefone]
    c.email = attrs[:email]
    c.endereco = attrs[:endereco]
    c.contato_responsavel = attrs[:contato_responsavel]
  end
end

puts "Clientes criados: #{Cliente.count}"

puts "Criando projetos..."

c1 = Cliente.find_by(cnpj: "12.345.678/0001-90")
c2 = Cliente.find_by(cnpj: "23.456.789/0001-01")
c3 = Cliente.find_by(cnpj: "34.567.890/0001-12")
c4 = Cliente.find_by(cnpj: "45.678.901/0001-23")
c5 = Cliente.find_by(cnpj: "56.789.012/0001-34")

projetos_data = [
  { titulo: "Manejo Florestal Sustentável - 500 hectares", cliente: c1, status: "concluido", valor: 45000, areas: [silvicultura] },
  { titulo: "Sistema IoT para Monitoramento de Irrigação", cliente: c2, status: "em_andamento", valor: 32000, areas: [sistemas, agro] },
  { titulo: "Plano de Negócios - Expansão da Serraria", cliente: c3, status: "aprovado", valor: 18000, areas: [mecanizacao] },
  { titulo: "Certificação FSC para Manejo Florestal", cliente: c4, status: "pendente", valor: 55000, areas: [silvicultura] },
  { titulo: "Automação de Linha de Processamento", cliente: c5, status: "pendente", valor: 28000, areas: [sistemas, mecanizacao] },
  { titulo: "Análise de Solo e Recomendação de Adubação", cliente: c1, status: "em_andamento", valor: 12000, areas: [agro] },
  { titulo: "Projeto de Reflorestamento de Nascentes", cliente: c2, status: "aprovado", valor: 38000, areas: [silvicultura] },
  { titulo: "Consultoria em Logística de Cadeia de Frio", cliente: c3, status: "reprovado", valor: 22000, areas: [mecanizacao] },
]

projetos_data.each do |attrs|
  cliente = attrs[:cliente]
  next unless cliente

  areas = attrs.delete(:areas)
  projeto = Projeto.find_or_create_by!(titulo: attrs[:titulo]) do |p|
    p.cliente = cliente
    p.status = attrs[:status]
    p.valor = attrs[:valor]
    p.data_criacao = Date.current - rand(1..60).days
    p.diretoria = presidente
  end

  if areas && projeto.persisted?
    areas.each { |a| ProjetoArea.find_or_create_by!(projeto: projeto, area_atuacao: a) }
  end
end

puts "Projetos criados: #{Projeto.count}"

puts "Criando financeiros..."

Projeto.where(status: %w[concluido em_andamento aprovado]).each do |projeto|
  Financeiro.find_or_create_by!(projeto: projeto, tipo: "entrada", data: projeto.data_criacao + 5.days) do |f|
    f.valor = projeto.valor * 0.5
    f.descricao = "Primeira parcela - #{projeto.titulo}"
  end

  if projeto.status == "concluido"
    Financeiro.find_or_create_by!(projeto: projeto, tipo: "entrada", data: Date.current - 10.days) do |f|
      f.valor = projeto.valor * 0.5
      f.descricao = "Segunda parcela - #{projeto.titulo}"
    end
  end

  Financeiro.find_or_create_by!(projeto: projeto, tipo: "despesa", data: Date.current - 5.days) do |f|
    f.valor = projeto.valor * 0.15
    f.descricao = "Material de escritório e transporte"
  end
end

# Despesas sem projeto (infraestrutura da EJ)
Financeiro.find_or_create_by!(projeto: nil, tipo: "infraestrutura", data: Date.current - 20.days) do |f|
  f.valor = 450
  f.descricao = "Internet e telefone do escritório"
  f.categoria = "Infraestrutura"
end

Financeiro.find_or_create_by!(projeto: nil, tipo: "evento", data: Date.current - 3.days) do |f|
  f.valor = 1200
  f.descricao = "Material para evento de recepção dos calouros"
  f.categoria = "Eventos"
end

puts "Financeiros criados: #{Financeiro.count}"

puts "Criando contratos..."

Projeto.where(status: %w[aprovado em_andamento concluido]).each do |projeto|
  Contrato.find_or_create_by!(projeto: projeto) do |c|
    c.valor = projeto.valor
    c.periodo_inicio = projeto.data_inicio || projeto.data_criacao
    c.periodo_fim = projeto.prazo || (Date.current + 90.days)
    c.clausulas = "Contrato de prestação de serviços de consultoria júnior referente ao projeto \"#{projeto.titulo}\"."
    c.status = projeto.status == "concluido" ? "finalizado" : "ativo"
  end
end

puts "Contratos criados: #{Contrato.count}"

puts "Alocando colaboradores..."

# Aloca alunos nos projetos aprovados/em andamento, respeitando o limite de
# 480h (validação do model PrestadorServico).
alocacoes = [
  { projeto_titulo: "Sistema IoT para Monitoramento de Irrigação", ras: %w[2025001 2025005] },
  { projeto_titulo: "Análise de Solo e Recomendação de Adubação", ras: %w[2025002 2025010] },
  { projeto_titulo: "Plano de Negócios - Expansão da Serraria", ras: %w[2025003 2025007] },
  { projeto_titulo: "Projeto de Reflorestamento de Nascentes", ras: %w[2025006 2025009] },
]

alocacoes.each_with_index do |alocacao, indice|
  projeto = Projeto.find_by(titulo: alocacao[:projeto_titulo])
  next unless projeto

  alocacao[:ras].each do |ra|
    colaborador = Colaborador.find_by(ra: ra)
    next unless colaborador

    PrestadorServico.find_or_create_by!(projeto: projeto, colaborador: colaborador) do |ps|
      ps.horas_alocadas = 60 + (indice * 10)
      ps.data_inicio = projeto.data_inicio || projeto.data_criacao
      ps.data_fim = projeto.prazo
    end

    # Espelha as horas alocadas no total de AACC do colaborador.
    colaborador.update!(horas_aacc: colaborador.prestador_servicos.sum(:horas_alocadas))
  end
end

puts "Alocações criadas: #{PrestadorServico.count}"

puts "Criando prospecções..."

prospeccoes_data = [
  {
    cliente: c3,
    status: "pendente",
    tags: "silvicultura, serraria, expansão",
    noticias: "Serraria da região busca ampliar linha de beneficiamento de madeira.",
    periodo_contrato: "2024-2025"
  },
  {
    cliente: c4,
    status: "analisando",
    tags: "silvicultura, certificação, fsc",
    noticias: "Grupo florestal anuncia nova área de manejo certificado no interior paulista.",
    periodo_contrato: "2025-2026"
  },
  {
    cliente: c5,
    status: "pendente",
    tags: "agroindustria, automação",
    noticias: "Agropecuária investe em automação da linha de processamento.",
    periodo_contrato: "2025"
  }
]

prospeccoes_data.each do |attrs|
  Prospeccao.find_or_create_by!(cliente: attrs[:cliente], tags: attrs[:tags]) do |p|
    p.status = attrs[:status]
    p.noticias = attrs[:noticias]
    p.periodo_contrato = attrs[:periodo_contrato]
    p.data_captacao = Date.current - rand(5..40).days
    p.observacoes_ml = "Tags geradas por palavras-chave (serviço Rust)."
  end
end

puts "Prospecções criadas: #{Prospeccao.count}"

puts "Seeds concluídos com sucesso!"
puts "Resumo:"
puts "  - Diretoria: #{Diretoria.count}"
puts "  - Colaboradores: #{Colaborador.count}"
puts "  - Clientes: #{Cliente.count}"
puts "  - Projetos: #{Projeto.count}"
puts "  - Áreas: #{AreaAtuacao.count}"
puts "  - Financeiros: #{Financeiro.count}"
puts ""
puts "=== CREDENCIAIS DE TESTE ==="
puts "Presidente: RA 2024001 / Senha 123456"
puts "Vice:       RA 2024002 / Senha 123456"
puts "Financeiro: RA 2024003 / Senha 123456"
puts "Técnico:    RA 2024004 / Senha 123456"
puts "Comercial:  RA 2024005 / Senha 123456"
