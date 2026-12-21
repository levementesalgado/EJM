module Api
  module V1
    class ProspeccoesController < ApplicationController
      before_action :set_prospeccao, only: [:show, :update, :analisar, :rastrear, :converter, :perder]
      before_action :require_gerenciar_projetos!,
                    only: [:create, :update, :analisar, :rastrear, :converter, :perder]

      def index
        prospeccoes = Prospeccao.includes(:cliente).order(created_at: :desc)
        prospeccoes = prospeccoes.where(status: params[:status]) if params[:status].present?

        render json: prospeccoes.map { |p| prospeccao_json(p) }
      end

      def show
        render json: prospeccao_json(@prospeccao)
      end

      def create
        @prospeccao = Prospeccao.new(prospeccao_params)
        if @prospeccao.save
          render json: prospeccao_json(@prospeccao), status: :created
        else
          render json: { errors: @prospeccao.errors.full_messages }, status: :unprocessable_entity
        end
      end

      def update
        if @prospeccao.update(prospeccao_params)
          render json: prospeccao_json(@prospeccao)
        else
          render json: { errors: @prospeccao.errors.full_messages }, status: :unprocessable_entity
        end
      end

      def analisar
        unless @prospeccao.pode_analisar?
          return render json: { error: 'Só é possível analisar prospecções pendentes ou em análise' }, status: :unprocessable_entity
        end

        @prospeccao.update!(status: 'analisando')

        render json: {
          message: 'Análise iniciada. O serviço Rust processará os dados.',
          prospeccao: prospeccao_json(@prospeccao)
        }
      end

      def rastrear
        empresa = params[:empresa_nome].presence || @prospeccao.cliente&.razao_social
        resultado = RastrearNoticias.para(empresa)

        if resultado.erro
          return render json: {
            error: "não foi possível rastrear notícias: #{resultado.erro}",
            status: resultado.status
          }, status: :service_unavailable
        end

        @prospeccao.update!(
          noticias: resultado.noticias.join("\n"),
          periodo_contrato: resultado.periodo_contrato.presence || @prospeccao.periodo_contrato
        )

        render json: {
          message: resultado.noticias.empty? ? 'Nenhuma notícia encontrada.' : "#{resultado.noticias.size} notícia(s) encontrada(s).",
          status: resultado.status,
          noticias: resultado.noticias,
          prospeccao: prospeccao_json(@prospeccao)
        }
      end

      def converter
        @prospeccao.converter!
        render json: { message: 'Prospecção convertida em cliente!', prospeccao: prospeccao_json(@prospeccao) }
      end

      def perder
        @prospeccao.perder!
        render json: { message: 'Prospecção marcada como perdida.', prospeccao: prospeccao_json(@prospeccao) }
      end

      private

      def set_prospeccao
        @prospeccao = Prospeccao.find(params[:id])
      end

      def prospeccao_params
        params.require(:prospeccao).permit(:cliente_id, :tags, :noticias, :periodo_contrato, :status, :observacoes_ml, :data_captacao)
      end

      def prospeccao_json(prospeccao)
        {
          id: prospeccao.id,
          status: prospeccao.status,
          tags: prospeccao.tags,
          noticias: prospeccao.noticias,
          periodo_contrato: prospeccao.periodo_contrato,
          observacoes_ml: prospeccao.observacoes_ml,
          data_captacao: prospeccao.data_captacao,
          created_at: prospeccao.created_at,
          cliente: prospeccao.cliente&.as_json(only: [:id, :razao_social, :cnpj])
        }
      end
    end
  end
end
