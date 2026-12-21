module Api
  module V1
    class ClientesController < ApplicationController
      before_action :set_cliente, only: [:show, :update, :destroy]
      before_action :require_admin!, only: [:destroy]

      def index
        @clientes = Cliente.includes(:projetos)
                           .busca_textual(params[:search], 'razao_social', 'cnpj', 'email')
        @clientes = @clientes.order(:razao_social)

        render json: @clientes.map { |c| cliente_json(c) }
      end

      def show
        render json: cliente_detalhes_json(@cliente)
      end

      def create
        @cliente = Cliente.new(cliente_params)
        if @cliente.save
          render json: cliente_json(@cliente), status: :created
        else
          render json: { errors: @cliente.errors.full_messages }, status: :unprocessable_entity
        end
      end

      def update
        if @cliente.update(cliente_params)
          render json: cliente_json(@cliente)
        else
          render json: { errors: @cliente.errors.full_messages }, status: :unprocessable_entity
        end
      end

      def destroy
        if @cliente.projetos.exists?
          return render json: { error: 'Não é possível excluir cliente com projetos vinculados' }, status: :unprocessable_entity
        end
        @cliente.destroy
        head :no_content
      end

      private

      def set_cliente
        @cliente = Cliente.find(params[:id])
      end

      def cliente_params
        params.require(:cliente).permit(:razao_social, :cnpj, :telefone, :email, :endereco, :contato_responsavel)
      end

      def cliente_json(cliente)
        # projeto carregado uma vez (includes no index): evita N+1.
        projetos = cliente.projetos

        {
          id: cliente.id,
          razao_social: cliente.razao_social,
          cnpj: cliente.cnpj,
          telefone: cliente.telefone,
          email: cliente.email,
          endereco: cliente.endereco,
          contato_responsavel: cliente.contato_responsavel,
          total_projetos: projetos.size,
          projetos_ativos: projetos.count { |p| p.status.in?(%w[pendente aprovado em_andamento]) },
          created_at: cliente.created_at
        }
      end

      def cliente_detalhes_json(cliente)
        cliente_json(cliente).merge(
          projetos: cliente.projetos.order(created_at: :desc).map { |p|
            { id: p.id, titulo: p.titulo, status: p.status, valor: p.valor&.to_f }
          }
        )
      end
    end
  end
end
