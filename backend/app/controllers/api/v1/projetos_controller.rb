module Api
  module V1
    class ProjetosController < ApplicationController
      before_action :set_projeto, only: [:show, :update, :destroy, :aprovar, :reprovar, :iniciar, :concluir, :alocar_prestador]
      before_action :require_gerenciar_projetos!,
                    only: [:update, :destroy, :aprovar, :reprovar, :iniciar, :concluir, :alocar_prestador]

      def index
        @projetos = Projeto.includes(:cliente, :area_atuacoes, :diretoria)
        @projetos = @projetos.por_status(params[:status]) if params[:status].present?

        if params[:search].present?
          @projetos = @projetos.joins(:cliente).busca_textual(
            params[:search], 'projetos.titulo', 'projetos.descricao', 'clientes.razao_social'
          )
        end

        @projetos = @projetos.recentes

        render json: @projetos.map { |p| projeto_json(p) }
      end

      def show
        render json: projeto_detalhes_json(@projeto)
      end

      def create
        @projeto = Projeto.new(projeto_params)
        @projeto.diretoria = @current_diretor

        if @projeto.save
          render json: projeto_json(@projeto), status: :created
        else
          render json: { errors: @projeto.errors.full_messages }, status: :unprocessable_entity
        end
      end

      def update
        if @projeto.update(projeto_params)
          render json: projeto_json(@projeto)
        else
          render json: { errors: @projeto.errors.full_messages }, status: :unprocessable_entity
        end
      end

      def destroy
        unless @projeto.status.in?(%w[pendente reprovado cancelado])
          return render json: { error: 'Só é possível excluir projetos pendentes, reprovados ou cancelados' }, status: :forbidden
        end
        @projeto.destroy
        head :no_content
      end

      def aprovar
        unless @projeto.pode_aprovar?
          return render json: { error: 'Só é possível aprovar projetos pendentes' }, status: :unprocessable_entity
        end

        if @projeto.update(status: 'aprovado')
          render json: projeto_json(@projeto)
        else
          render json: { errors: @projeto.errors.full_messages }, status: :unprocessable_entity
        end
      end

      def reprovar
        unless @projeto.status == 'pendente'
          return render json: { error: 'Só é possível reprovar projetos pendentes' }, status: :unprocessable_entity
        end

        if @projeto.update(status: 'reprovado', motivo_reprovacao: params[:motivo])
          render json: projeto_json(@projeto)
        else
          render json: { errors: @projeto.errors.full_messages }, status: :unprocessable_entity
        end
      end

      def iniciar
        unless @projeto.pode_iniciar?
          return render json: { error: 'Só é possível iniciar projetos aprovados' }, status: :unprocessable_entity
        end

        if @projeto.update(status: 'em_andamento', data_inicio: Date.current)
          render json: projeto_json(@projeto)
        else
          render json: { errors: @projeto.errors.full_messages }, status: :unprocessable_entity
        end
      end

      def concluir
        unless @projeto.pode_concluir?
          return render json: { error: 'Só é possível concluir projetos em andamento' }, status: :unprocessable_entity
        end

        if @projeto.update(status: 'concluido', data_fim: Date.current)
          render json: projeto_json(@projeto)
        else
          render json: { errors: @projeto.errors.full_messages }, status: :unprocessable_entity
        end
      end

      def alocar_prestador
        prestador = PrestadorServico.new(
          colaborador_id: params[:colaborador_id],
          projeto: @projeto,
          horas_alocadas: params[:horas_alocadas],
          data_inicio: params[:data_inicio],
          data_fim: params[:data_fim]
        )

        if prestador.save
          render json: prestador.as_json(include: [:colaborador]), status: :created
        else
          render json: { errors: prestador.errors.full_messages }, status: :unprocessable_entity
        end
      end

      private

      def set_projeto
        @projeto = Projeto.find(params[:id])
      end

      def projeto_params
        # status e motivo_reprovacao só mudam pelas ações dedicadas
        # (aprovar/reprovar/iniciar/concluir), que validam a transição.
        params.require(:projeto).permit(:titulo, :descricao, :cliente_id, :valor, :prazo, :observacoes, area_atuacao_ids: [])
      end

      def projeto_json(projeto)
        {
          id: projeto.id,
          titulo: projeto.titulo,
          descricao: projeto.descricao,
          status: projeto.status,
          valor: projeto.valor&.to_f,
          prazo: projeto.prazo,
          data_criacao: projeto.data_criacao,
          data_inicio: projeto.data_inicio,
          data_fim: projeto.data_fim,
          observacoes: projeto.observacoes,
          created_at: projeto.created_at,
          updated_at: projeto.updated_at,
          cliente: projeto.cliente&.as_json(only: [:id, :razao_social, :cnpj]),
          areas: projeto.area_atuacoes.pluck(:nome),
          responsavel: projeto.diretoria&.as_json(only: [:id, :nome, :cargo]),
          total_horas: projeto.total_horas,
          colaboradores: projeto.colaboradores.pluck(:nome)
        }
      end

      def projeto_detalhes_json(projeto)
        contrato = projeto.contrato
        projeto_json(projeto).merge(
          prestador_servicos: projeto.prestador_servicos.as_json(include: { colaborador: { only: [:id, :nome, :ra, :curso] } }),
          contrato: contrato && contrato.as_json.merge('valor' => contrato.valor&.to_f),
          financeiros: projeto.financeiros.map { |f| f.as_json.merge('valor' => f.valor&.to_f) }
        )
      end
    end
  end
end
