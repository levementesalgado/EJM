module Api
  module V1
    # Inferência de perfis de clientes/prospecções e cruzamento com os alunos
    # disponíveis, calculados pelo serviço Rust (MLP 8-8-1 + similaridade).
    class InteligenciaController < ApplicationController
      def index
        resultado = InteligenciaClientes.gerar

        if resultado.erro
          render json: { error: "não foi possível gerar a inteligência: #{resultado.erro}" },
                 status: :service_unavailable
        else
          render json: resultado.dados
        end
      end
    end
  end
end
